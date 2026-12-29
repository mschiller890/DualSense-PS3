OUTPUT_FORMAT("elf64-powerpc")
OUTPUT_ARCH(powerpc:common64)
ENTRY(_start)
SECTIONS
{
	. = 0;
	/* GCC -Os may outline register saves/restores into .sfpr. The raw
	 * payload copies only .text, so these executable helpers belong here. */
	.text : { *(.text.start) *(.text .text.*) *(.sfpr .sfpr.*) }
	.opd  : { *(.opd) }
	.rodata : { *(.rodata .rodata.*) }
	.toc  : { *(.toc .got) }
	.data : { *(.data .data.*) }
	.bss  : { *(.bss .bss.*) *(COMMON) }
	/DISCARD/ : { *(.comment) *(.note*) *(.eh_frame) }
}
