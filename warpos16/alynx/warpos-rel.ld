/* Intermediate PPC ELF only. Keep the 12 small-data objects used by the
   WarpOS stubs addressable via r2, outside the large regular BSS/data. */
SECTIONS
{
  .text    : { *(.text .text.*) }
  .tocd    : { *(.tocd .tocd.*) }
  .wosstack : { *(.data.__stack) }
  .wosbases (NOLOAD) : {
    *(.bss.ConsoleDevice .bss.GfxBase .bss.IntuitionBase .bss.LocaleBase)
    *(.bss.UtilityBase .bss.WorkbenchBase .bss.IconBase .bss.IFFParseBase)
    *(.bss.SocketBase .bss.GadToolsBase .bss.AslBase)
  }
  .rodata  : { *(.rodata .rodata.*) }
  .data    : { *(.data .data.*) }
  .bss (NOLOAD) : { *(.bss .bss.*) *(COMMON) }
}
