idf_component_register(
    SRCS "hal_esp32.c" "lcd_console.c"
         "../../../kernel/console.c"
         "../../../kernel/ramfs.c"
         "../../../kernel/shell.c"
         "../../../kernel/kmain.c"
         "../../../kernel/script.c"
         "../../../kernel/pkg.c"
    INCLUDE_DIRS "../../../kernel")
target_compile_definitions(${COMPONENT_LIB} PRIVATE FS_ARENA=32768)
