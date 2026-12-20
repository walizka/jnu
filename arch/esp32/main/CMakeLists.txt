idf_component_register(
    SRCS "hal_esp32.c" "lcd_console.c" "net_esp32.c"
         "../../../kernel/console.c"
         "../../../kernel/ramfs.c"
         "../../../kernel/kmain.c"
         "../../../yadwos/init.c"
         "../../../yadwos/shell.c"
         "../../../yadwos/script.c"
         "../../../yadwos/pkg.c"
    INCLUDE_DIRS "../../../kernel" "../../../yadwos")
target_compile_definitions(${COMPONENT_LIB} PRIVATE FS_ARENA=32768)
