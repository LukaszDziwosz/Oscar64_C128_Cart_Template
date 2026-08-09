// The C128 cartridge reset vector is at $8000, so the runtime startup code
// must be emitted into the ROM image rather than the default RAM startup area.
#pragma section(startup, 0)
#pragma region(startup, 0x8000, 0x8080, , 0, { startup })
#pragma region(main, 0x1d00, 0x8000, , , { bss, stack, heap, lowcode })

#include <c128/vdc.h>
#include <c64/kernalio.h>

enum
{
	VDC_WIDTH = 80,
	VDC_HEIGHT = 25,
	VDC_TEXT_RAM = 0x0000,
	VDC_ATTR_RAM = 0x0800,
	VIC_WIDTH = 40,
	VIC_HEIGHT = 25,
	VIC_TEXT_RAM = 0x0400,
	VIC_COLOR_RAM = 0xd800,
	VDC_SPACE = 0x20,
	VDC_CYAN = 7
};

#define DIRECTORY_DEVICE 8
#define DIRECTORY_FILE_NUMBER 2
#define DIRECTORY_MAX_ENTRIES 16
#define DIRECTORY_TEXT_MAX 28

struct DirectoryEntry
{
	unsigned blocks;
	char text[DIRECTORY_TEXT_MAX + 1];
};

static struct DirectoryEntry directory_entries[DIRECTORY_MAX_ENTRIES];
static char directory_title[DIRECTORY_TEXT_MAX + 1];
static char directory_name[2];
static unsigned directory_count;
static char directory_error;
static char active_80_columns;

static char pet_to_screen(char value)
{
	if (value > 63 && value < 96)
		return value - 64;
	if (value > 95 && value < 128)
		return value - 32;
	return value;
}

static char is_80_columns(void)
{
	// C128 KERNAL screen flag: bit 7 is set when the 80-column VDC screen
	// is active.  Deliberately do not call $FF5F here: that would force 80
	// columns and defeat the user's current display choice.
	return (*(volatile unsigned char *)0x00d7 & 0x80) != 0;
}

static void initialize_vdc_80x25(void)
{
	// A cartridge is entered before the normal C128 desktop has configured
	// the VDC, so establish the standard PAL 80x25 text layout ourselves.
	vdc_reg_write(VDCR_HSTART, 0x80);
	vdc_reg_write(VDCR_DISP_ADDRH, 0x00);
	vdc_reg_write(VDCR_DISP_ADDRL, 0x00);
	vdc_reg_write(VDCR_ATTR_ADDRH, 0x08);
	vdc_reg_write(VDCR_ATTR_ADDRL, 0x00);
	vdc_reg_write(VDCR_CHAR_ADDRH, 0x20);
	vdc_reg_write(VDCR_HTOTAL, 0x7f);
	vdc_reg_write(VDCR_VTOTAL, 0x26);
	vdc_reg_write(VDCR_VADJUST, 0xe0);
	vdc_reg_write(VDCR_VDISPLAY, 0x19);
	vdc_reg_write(VDCR_VSYNC, 0x20);
	vdc_reg_write(VDCR_LACE, 0xfc);
	vdc_reg_write(VDCR_CSIZE, 0xe7);
	vdc_reg_write(VDCR_REFRESH, 0x7e);
	vdc_reg_write(VDCR_COLOR, 0x00);
	vdc_reg_write(VDCR_HSTART, 0x7d);
}

static void vdc_clear(char attribute)
{
	vdc_mem_addr(VDC_TEXT_RAM);
	for (unsigned i = 0; i < VDC_WIDTH * VDC_HEIGHT; ++i)
		vdc_mem_write(VDC_SPACE);

	vdc_mem_addr(VDC_ATTR_RAM);
	for (unsigned i = 0; i < VDC_WIDTH * VDC_HEIGHT; ++i)
		vdc_mem_write(attribute);
}

static void vdc_print(char x, char y, const char *text, char attribute)
{
	unsigned address = VDC_TEXT_RAM + (unsigned)y * VDC_WIDTH + x;
	unsigned length = 0;

	vdc_mem_addr(address);
	while (text[length])
		vdc_mem_write(pet_to_screen(text[length++]));

	vdc_mem_addr(VDC_ATTR_RAM + address);
	while (length--)
		vdc_mem_write(attribute);
}

static void vic_clear(char attribute)
{
	volatile char *screen = (volatile char *)VIC_TEXT_RAM;
	volatile char *color = (volatile char *)VIC_COLOR_RAM;

	for (unsigned i = 0; i < VIC_WIDTH * VIC_HEIGHT; ++i)
	{
		screen[i] = VDC_SPACE;
		color[i] = attribute;
	}
}

static void vic_print(char x, char y, const char *text, char attribute)
{
	volatile char *screen = (volatile char *)VIC_TEXT_RAM;
	volatile char *color = (volatile char *)VIC_COLOR_RAM;
	unsigned address = (unsigned)y * VIC_WIDTH + x;

	while (*text)
	{
		screen[address] = pet_to_screen(*text++);
		color[address++] = attribute;
	}
}

static void draw_text(char x, char y, const char *text)
{
	if (active_80_columns)
		vdc_print(x, y, text, VDC_CYAN);
	else
		vic_print(x, y, text, VDC_CYAN);
}

static void draw_unsigned(char x, char y, unsigned value)
{
	char text[6];
	unsigned length = 0;

	do
	{
		text[length++] = '0' + value % 10;
		value /= 10;
	}
	while (value);

	for (unsigned i = 0; i < length / 2; ++i)
	{
		char swap = text[i];
		text[i] = text[length - i - 1];
		text[length - i - 1] = swap;
	}
	text[length] = 0;
	draw_text(x, y, text);
}

static void directory_copy_text(char *destination, const char *source)
{
	unsigned output = 0;

	for (unsigned input = 0; source[input] && output < DIRECTORY_TEXT_MAX; ++input)
	{
		// Directory titles and filenames use quotes and $A0 padding.  The
		// file-manager view keeps the meaningful PETSCII text only.
		if (source[input] != '"' && (unsigned char)source[input] != 0xa0)
			destination[output++] = source[input];
	}
	destination[output] = 0;
}

static void read_directory(void)
{
	char value;

	directory_count = 0;
	directory_title[0] = 0;
	directory_error = KRNIO_OK;
	directory_name[0] = '$';
	directory_name[1] = 0;

	krnio_clrchn();
	// C128 KERNAL file I/O carries RAM-bank metadata separately from the
	// filename pointer.  Keep the "$" filename in writable bank-0 RAM (not
	// cartridge ROM) before making that bank explicit to SETNAM/OPEN.
	krnio_setbnk(0, 0);
	krnio_setnam(directory_name);
	if (!krnio_open(DIRECTORY_FILE_NUMBER, DIRECTORY_DEVICE, 0))
	{
		directory_error = krnio_status();
		return;
	}

	if (!krnio_chkin(DIRECTORY_FILE_NUMBER))
	{
		directory_error = krnio_status();
		krnio_close(DIRECTORY_FILE_NUMBER);
		return;
	}

	// A directory is delivered as a BASIC program.  Do not call READST after
	// each CHRIN: IEC devices can report EOI ($40) together with a queued
	// status bit while still returning a valid directory byte.  This follows
	// Oscar64's own diskdir sample and treats the BASIC line terminators as the
	// end-of-record markers.
	krnio_chrin();
	krnio_chrin();

	while (directory_count < DIRECTORY_MAX_ENTRIES)
	{
		char link_low;
		char link_high;
		char block_low;
		char block_high;
		char line[DIRECTORY_TEXT_MAX + 1];
		unsigned length = 0;

		link_low = krnio_chrin();
		link_high = krnio_chrin();
		if (!link_low && !link_high)
			break;
		block_low = krnio_chrin();
		block_high = krnio_chrin();

		while ((value = krnio_chrin()) != 0)
		{
			if (length < DIRECTORY_TEXT_MAX)
				line[length++] = value;
		}
		line[length] = 0;

		if (!(unsigned char)block_low && !(unsigned char)block_high)
			directory_copy_text(directory_title, line);
		else
		{
			directory_entries[directory_count].blocks =
				(unsigned char)block_low | ((unsigned char)block_high << 8);
			directory_copy_text(directory_entries[directory_count].text, line);
			++directory_count;
		}
	}

	krnio_clrchn();
	krnio_close(DIRECTORY_FILE_NUMBER);
}

static void render_directory(void)
{
	if (active_80_columns)
		vdc_clear(VDC_CYAN);
	else
		vic_clear(VDC_CYAN);

	draw_text(2, 1, "C128 FILE MANAGER 0.1");
	draw_text(2, 3, "DEVICE 8  DIRECTORY");

	if (directory_error)
	{
		draw_text(2, 6, "DIRECTORY READ ERROR");
		draw_text(2, 8, "KERNAL STATUS:");
		draw_unsigned(17, 8, (unsigned char)directory_error);
		return;
	}

	draw_text(2, 5, directory_title);
	for (unsigned i = 0; i < directory_count; ++i)
	{
		draw_unsigned(2, 7 + i, directory_entries[i].blocks);
		draw_text(8, 7 + i, directory_entries[i].text);
	}
}

int main(void)
{
	active_80_columns = is_80_columns();
	if (active_80_columns)
		initialize_vdc_80x25();

	if (active_80_columns)
		vdc_clear(VDC_CYAN);
	else
		vic_clear(VDC_CYAN);
	draw_text(2, 1, "C128 FILE MANAGER 0.1");
	draw_text(2, 3, "READING DEVICE 8...");

	read_directory();
	render_directory();

	while (true)
		;
}
