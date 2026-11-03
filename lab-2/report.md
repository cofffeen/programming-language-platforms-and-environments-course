# Лабораторная работа 2

## Окружение

Linux x86-64 в Docker, GCC 14.4.0, GNU binutils 2.44.

## Этап 0. Базовый анализ размеров файлов и секций

**Вопросы:**
1. 
```
size main.o core.o legacy.o hotfix.o
   text    data     bss     dec     hex filename
    118       0       0     118      76 main.o
    266    4040   50000   54306    d422 core.o
    172       0       4     176      b0 legacy.o
    127       0       0     127      7f hotfix.o
```
2.
```
ls -l main.o core.o legacy.o hotfix.o
-rw------- 1 root root 6200 Nov  2 20:10 core.o
-rw------- 1 root root 1456 Nov  2 20:10 hotfix.o
-rw------- 1 root root 1608 Nov  2 20:11 legacy.o
-rw------- 1 root root 1448 Nov  2 20:10 main.o
```
core.o имеет аномально большое значение bss 50000 байт, хотя размер самого файла на диске составляет 6200 байт. bss предназначена для неинициализированных или нулевых данных. Их содержимое не хранится в файле: записываются только размер и параметры секции. При загрузке исполняемой программы для этих данных выделяется память, заполненная нулями

## Этап 1. Извлечение строк

Команды и выводы:
```
root@751685a8c148:/work/lab-2# readelf -SW core.o
There are 16 section headers, starting at offset 0x1438:

Section Headers:
  [Nr] Name              Type            Address          Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            0000000000000000 000000 000000 00      0   0  0
  [ 1] .text             PROGBITS        0000000000000000 000040 000046 00  AX  0   0  1
  [ 2] .rela.text        RELA            0000000000000000 0012e8 000078 18   I 13   1  8
  [ 3] .data             PROGBITS        0000000000000000 000088 000fc0 00  WA  0   0 32
  [ 4] .bss              NOBITS          0000000000000000 001048 00c350 00  WA  0   0 32
  [ 5] .rodata           PROGBITS        0000000000000000 001048 00004c 00   A  0   0 16
  [ 6] .data.rel.local   PROGBITS        0000000000000000 001098 000008 00  WA  0   0  8
  [ 7] .rela.data.rel.local RELA            0000000000000000 001360 000018 18   I 13   6  8
  [ 8] .comment          PROGBITS        0000000000000000 0010a0 000027 01  MS  0   0  1
  [ 9] .note.GNU-stack   PROGBITS        0000000000000000 0010c7 000000 00      0   0  1
  [10] .note.gnu.property NOTE            0000000000000000 0010c8 000020 00   A  0   0  8
  [11] .eh_frame         PROGBITS        0000000000000000 0010e8 000058 00   A  0   0  8
  [12] .rela.eh_frame    RELA            0000000000000000 001378 000030 18   I 13  11  8
  [13] .symtab           SYMTAB          0000000000000000 001140 000138 18     14   7  8
  [14] .strtab           STRTAB          0000000000000000 001278 00006c 00      0   0  1
  [15] .shstrtab         STRTAB          0000000000000000 0013a8 000089 00      0   0  1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
  L (link order), O (extra OS processing required), G (group), T (TLS),
  C (compressed), x (unknown), o (OS specific), E (exclude),
  D (mbind), l (large), p (processor specific)
root@751685a8c148:/work/lab-2# readelf -SW legacy.o
There are 13 section headers, starting at offset 0x308:

Section Headers:
  [Nr] Name              Type            Address          Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            0000000000000000 000000 000000 00      0   0  0
  [ 1] .text             PROGBITS        0000000000000000 000040 000034 00  AX  0   0  1
  [ 2] .rela.text        RELA            0000000000000000 000220 000048 18   I 10   1  8
  [ 3] .data             PROGBITS        0000000000000000 000074 000000 00  WA  0   0  1
  [ 4] .bss              NOBITS          0000000000000000 000074 000004 00  WA  0   0  4
  [ 5] .comment          PROGBITS        0000000000000000 000074 000027 01  MS  0   0  1
  [ 6] .note.GNU-stack   PROGBITS        0000000000000000 00009b 000000 00      0   0  1
  [ 7] .note.gnu.property NOTE            0000000000000000 0000a0 000020 00   A  0   0  8
  [ 8] .eh_frame         PROGBITS        0000000000000000 0000c0 000058 00   A  0   0  8
  [ 9] .rela.eh_frame    RELA            0000000000000000 000268 000030 18   I 10   8  8
  [10] .symtab           SYMTAB          0000000000000000 000118 0000c0 18     11   6  8
  [11] .strtab           STRTAB          0000000000000000 0001d8 000046 00      0   0  1
  [12] .shstrtab         STRTAB          0000000000000000 000298 00006c 00      0   0  1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
  L (link order), O (extra OS processing required), G (group), T (TLS),
  C (compressed), x (unknown), o (OS specific), E (exclude),
  D (mbind), l (large), p (processor specific)
root@751685a8c148:/work/lab-2# readelf -SW hotfix.o
There are 13 section headers, starting at offset 0x270:

Section Headers:
  [Nr] Name              Type            Address          Off    Size   ES Flg Lk Inf Al
  [ 0]                   NULL            0000000000000000 000000 000000 00      0   0  0
  [ 1] .text             PROGBITS        0000000000000000 000040 000027 00  AX  0   0  1
  [ 2] .rela.text        RELA            0000000000000000 000188 000060 18   I 10   1  8
  [ 3] .data             PROGBITS        0000000000000000 000067 000000 00  WA  0   0  1
  [ 4] .bss              NOBITS          0000000000000000 000067 000000 00  WA  0   0  1
  [ 5] .comment          PROGBITS        0000000000000000 000067 000027 01  MS  0   0  1
  [ 6] .note.GNU-stack   PROGBITS        0000000000000000 00008e 000000 00      0   0  1
  [ 7] .note.gnu.property NOTE            0000000000000000 000090 000020 00   A  0   0  8
  [ 8] .eh_frame         PROGBITS        0000000000000000 0000b0 000038 00   A  0   0  8
  [ 9] .rela.eh_frame    RELA            0000000000000000 0001e8 000018 18   I 10   8  8
  [10] .symtab           SYMTAB          0000000000000000 0000e8 000078 18     11   3  8
  [11] .strtab           STRTAB          0000000000000000 000160 000023 00      0   0  1
  [12] .shstrtab         STRTAB          0000000000000000 000200 00006c 00      0   0  1
Key to Flags:
  W (write), A (alloc), X (execute), M (merge), S (strings), I (info),
  L (link order), O (extra OS processing required), G (group), T (TLS),
  C (compressed), x (unknown), o (OS specific), E (exclude),
  D (mbind), l (large), p (processor specific)
root@751685a8c148:/work/lab-2# strings -a core.o
System Initialized v1.0
FLAG{b1nary_4rch4eology_2026}
%s, Mode: %d
GCC: (Ubuntu 15.2.0-16ubuntu1) 15.2.0
core.c
large_buffer
internal_cleanup
system_mode
config_table
welcome_msg
secret_token
print_status
printf
.symtab
.strtab
.shstrtab
.rela.text
.data
.bss
.rodata
.rela.data.rel.local
.comment
.note.GNU-stack
.note.gnu.property
.rela.eh_frame
root@751685a8c148:/work/lab-2# readelf -p .rodata core.o

String dump of section '.rodata':
  [     0]  System Initialized v1.0
  [    20]  FLAG{b1nary_4rch4eology_2026}
  [    3e]  %s, Mode: %d\n
```

**Вопросы:**
3. В core.o строковые константы находятся в секции .rodata. Она предназначена для данных, доступных только для чтения
4. Командой readelf -p .rodata core.o найден токен: FLAG{b1nary_4rch4eology_2026}

## Этап 2. Извлечение символов

Команды и выводы:
```
root@751685a8c148:/work/lab-2# nm -A -S main.o core.o legacy.o hotfix.o
main.o:                 U apply_hotfix
main.o:0000000000000000 000000000000001e T main
main.o:                 U print_status
core.o:0000000000000020 0000000000000fa0 D config_table
core.o:0000000000000000 0000000000000012 t internal_cleanup
core.o:0000000000000000 000000000000c350 b large_buffer
core.o:0000000000000012 0000000000000034 T print_status
core.o:                 U printf
core.o:0000000000000020 000000000000001e R secret_token
core.o:0000000000000000 0000000000000004 D system_mode
core.o:0000000000000000 0000000000000008 D welcome_msg
legacy.o:000000000000001a 000000000000001a T apply_legacy_patch
legacy.o:0000000000000000 0000000000000004 b legacy_counter
legacy.o:0000000000000000 000000000000001a t legacy_helper
legacy.o:0000000000000004 0000000000000004 C system_mode
hotfix.o:0000000000000000 0000000000000027 T apply_hotfix
hotfix.o:0000000000000004 0000000000000004 C system_mode
root@751685a8c148:/work/lab-2# readelf -sW main.o

Symbol table '.symtab' contains 6 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS main.c
     2: 0000000000000000     0 SECTION LOCAL  DEFAULT    1 .text
     3: 0000000000000000    30 FUNC    GLOBAL DEFAULT    1 main
     4: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND print_status
     5: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND apply_hotfix
root@751685a8c148:/work/lab-2# readelf -sW core.o

Symbol table '.symtab' contains 13 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS core.c
     2: 0000000000000000     0 SECTION LOCAL  DEFAULT    1 .text
     3: 0000000000000000     0 SECTION LOCAL  DEFAULT    4 .bss
     4: 0000000000000000 50000 OBJECT  LOCAL  DEFAULT    4 large_buffer
     5: 0000000000000000     0 SECTION LOCAL  DEFAULT    5 .rodata
     6: 0000000000000000    18 FUNC    LOCAL  DEFAULT    1 internal_cleanup
     7: 0000000000000000     4 OBJECT  GLOBAL DEFAULT    3 system_mode
     8: 0000000000000020  4000 OBJECT  GLOBAL DEFAULT    3 config_table
     9: 0000000000000000     8 OBJECT  GLOBAL DEFAULT    6 welcome_msg
    10: 0000000000000020    30 OBJECT  GLOBAL DEFAULT    5 secret_token
    11: 0000000000000012    52 FUNC    GLOBAL DEFAULT    1 print_status
    12: 0000000000000000     0 NOTYPE  GLOBAL DEFAULT  UND printf
root@751685a8c148:/work/lab-2# readelf -sW legacy.o

Symbol table '.symtab' contains 8 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS legacy.c
     2: 0000000000000000     0 SECTION LOCAL  DEFAULT    1 .text
     3: 0000000000000000     0 SECTION LOCAL  DEFAULT    4 .bss
     4: 0000000000000000     4 OBJECT  LOCAL  DEFAULT    4 legacy_counter
     5: 0000000000000000    26 FUNC    LOCAL  DEFAULT    1 legacy_helper
     6: 0000000000000004     4 OBJECT  GLOBAL DEFAULT  COM system_mode
     7: 000000000000001a    26 FUNC    GLOBAL DEFAULT    1 apply_legacy_patch
root@751685a8c148:/work/lab-2# readelf -sW hotfix.o

Symbol table '.symtab' contains 5 entries:
   Num:    Value          Size Type    Bind   Vis      Ndx Name
     0: 0000000000000000     0 NOTYPE  LOCAL  DEFAULT  UND 
     1: 0000000000000000     0 FILE    LOCAL  DEFAULT  ABS hotfix.c
     2: 0000000000000000     0 SECTION LOCAL  DEFAULT    1 .text
     3: 0000000000000001     4 OBJECT  GLOBAL DEFAULT  COM system_mode
     4: 0000000000000000    39 FUNC    GLOBAL DEFAULT    1 apply_hotfix
```

**Вопросы:**
5. В нескольких модулях встречаются символы system_mode, print_status и apply_hotfix. Для функций это обычные пары: определение в одном модуле - ссылка из другого. Особого внимания требует system_mode, поскольку память под это имя заявлена сразу в трёх модулях
6. 
| Символ | Файл | Тип `nm` | `Ndx` | Размещение |
|---|---|---|---|---|
| `system_mode` | `core.o` | `D` | `3` | `.data`, размер 4 байта |
| `system_mode` | `legacy.o` | `C` | `COM` | COMMON, размер 4 байта |
| `system_mode` | `hotfix.o` | `C` | `COM` | COMMON, размер 4 байта |
| `print_status` | `main.o` | `U` | `UND` | Неопределённая ссылка |
| `print_status` | `core.o` | `T` | `1` | `.text` |
| `apply_hotfix` | `main.o` | `U` | `UND` | Неопределённая ссылка |
| `apply_hotfix` | `hotfix.o` | `T` | `1` | `.text` |
COMMON-символ ещё не размещён в конкретной секции объекта. Его окончательное размещение определяется при компоновке. Обозначение UND означает, что определение должен предоставить другой модуль

7.  В hotfix.c переменная объявлена как char system_mode[4]. В hotfix.o она представлена COMMON-символом размером 4 байта. В legacy.o одноимённый объект также имеет размер 4 байта и является COMMON-символом. В core.o находится обычное определение размером 4 байта в .data. Точный исходный тип переменной в этих двух модулях по таблице символов установить нельзя. При компоновке эти символы могут разрешиться в один общий объект. Если модули используют несовместимые типы или по-разному трактуют данные, запись символов 'A', 'B', 'C', '\0' из apply_hotfix изменит значение, используемое другими модулями. Совпадение размеров не гарантирует совместимости типов

## Этап 3. Попытка компоновки

```
gcc -fcommon core.o legacy.o hotfix.o main.o -o app
```

**Вопросы:**
8. Компоновка завершилась успешно, без ошибок и предупреждений. Обычное определение system_mode из core.o получило преимущество перед COMMON-символами из legacy.o и hotfix.o. Все обращения к этому имени разрешились в один объект. Компоновщик не проверяет совместимость исходных C-типов переменных, поэтому возможный конфликт интерпретации данных остался незамеченным

## Этап 4. Анализ исполняемого файла и фикс

**Вопросы:**
9.
```
root@751685a8c148:/work/lab-2# nm -S app | grep system_mode
0000000000404040 0000000000000004 D system_mode
```
В исполняемом файле system_mode находится в секции .data, что обозначается буквой D. Размер объекта - 4 байта. Компоновщик выбрал обычное определение из core.o, а не выделил отдельную память для COMMON-символов

```bash
gcc -fno-common main.o hotfix.o legacy.o core.o -o app_better
```

**Вопросы:**
10. Команда gcc -fno-common main.o hotfix.o legacy.o core.o -o app_better у меня завершилась без ошибок и предупреждений. Флаг -fno-common действует при компиляции исходного кода, но не изменяет COMMON-символы в готовых объектных файлах. Поэтому ожидаемая в условии ошибка не возникла
