idf_component_register(
    SRCS "hal_esp32.c" "lcd_console.c"
         "../../../kernel/console.c"
         "../../../kernel/ramfs.c"
         "../../../kernel/shell.c"
         "../../../kernel/kmain.c"
    INCLUDE_DIRS "../../../kernel")
