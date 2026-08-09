// The C128 cartridge reset vector is at $8000, so the runtime startup code
// must be emitted into the ROM image rather than the default RAM startup area.
#pragma section(startup, 0)
#pragma region(startup, 0x8000, 0x8080, , 0, { startup })
#pragma region(main, 0x1d00, 0x8000, , , { bss, stack, heap, lowcode })

#include <c128/vdc.h>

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

int main(void)
{
	if (is_80_columns())
	{
		initialize_vdc_80x25();
		vdc_clear(VDC_CYAN);
		vdc_print(33, 11, "HELLO, WORLD!", VDC_CYAN);
		vdc_print(23, 13, "C128 32 KB OSCAR64 CARTRIDGE", VDC_CYAN);
	}
	else
	{
		vic_clear(VDC_CYAN);
		vic_print(13, 11, "HELLO, WORLD!", VDC_CYAN);
		vic_print(3, 13, "C128 32 KB OSCAR64 CARTRIDGE", VDC_CYAN);
	}

	while (true)
		;
}
