# Лабораторная работа 3

## Окружение

Linux x86-64 в Docker, GCC 14.4.0, GNU binutils 2.44.

## Исходные файлы

Создайте три файла в одной директории.

**`vector_math.h`**
```c
#ifndef VECTOR_MATH_H
#define VECTOR_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

extern const char* get_lib_version(void);
int dot_product(const int* a, const int* b, int n);

#ifdef __cplusplus
}
#endif

#endif
```

**`vector_math.c`** 
```c
#include "vector_math.h"

static const char* LIB_VERSION = "v2.4.1-release";

const char* get_lib_version(void) {
    return LIB_VERSION;
}

int dot_product(const int* a, const int* b, int n) {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum += a[i] * b[i];
    }
    return sum;
}
```

**`main.cpp`**
```cpp
#include <cstdio>
#include <iostream>
#include "vector_math.h"

int main() {
    int v1[] = {1, 2, 3};
    int v2[] = {4, 5, 6};

    std::cout << "Library version: " << get_lib_version() << std::endl;
    std::cout << "Dot product result: " << dot_product(v1, v2, 3) << std::endl;

    return 0;
}
```

---
## Этап 1. Статическая библиотека (`.a`)

Команды и выводы:
```
root@751685a8c148:/work/lab-3# gcc -c vector_math.c -o vector_math.o
root@751685a8c148:/work/lab-3# ar rcs libmath_static.a vector_math.o
root@751685a8c148:/work/lab-3# g++ -c main.cpp -o main.o
root@751685a8c148:/work/lab-3# g++ main.o -L. -lmath_static -o app_static
root@751685a8c148:/work/lab-3# ar t libmath_static.a
vector_math.o
root@751685a8c148:/work/lab-3# nm main.o
                 U _ZNSolsEPFRSoS_E
                 U _ZNSolsEi
0000000000000027 r _ZNSt8__detail30__integer_to_chars_is_unsignedIjEE
0000000000000028 r _ZNSt8__detail30__integer_to_chars_is_unsignedImEE
0000000000000029 r _ZNSt8__detail30__integer_to_chars_is_unsignedIyEE
                 U _ZSt21ios_base_library_initv
                 U _ZSt4cout
                 U _ZSt4endlIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_
                 U _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc
                 U dot_product
                 U get_lib_version
0000000000000000 T main
root@751685a8c148:/work/lab-3# ./app_static
Library version: v2.4.1-release
Dot product result: 32
```

**Вопросы:**
1. Флаг r добавляет объектные файлы в архив или заменяет существующие элементы с теми же именами. Флаг c позволяет создать архив без предупреждения о его создании. Флаг s создаёт или обновляет индекс символов, используемый компоновщиком. При повторном выполнении команды элемент vector_math.o будет заменён в существующем архиве
2. Функция main имеет специальное назначение как точка входа в C++-программу. В используемой реализации её имя сохраняется как main, без C++ name mangling. Это позволяет стартовому коду вызвать её по известному имени

## Этап 2. Динамическая библиотека (`.so`)

Команды и выводы:
```
root@751685a8c148:/work/lab-3# gcc -c vector_math.c -o vector_math_nopic.o
root@751685a8c148:/work/lab-3# gcc -shared -o libmath_broken.so vector_math_nopic.o
root@751685a8c148:/work/lab-3# gcc -c -fPIC vector_math.c -o vector_math_pic.o
root@751685a8c148:/work/lab-3# gcc -shared -o libmath_dynamic.so vector_math_pic.o
root@751685a8c148:/work/lab-3# g++ main.o -L. -lmath_dynamic -o app_dynamic
```

**Вопросы:**
1. Сборка libmath_broken.so без -fPIC завершилась без ошибок и предупреждений. Проверка настроек GCC показала, что -fPIC и -fPIE отключены. Для данного исходного кода не возникло перемещений, препятствующих созданию разделяемой библиотеки, поэтому ожидаемая в условии ошибка не произошла
2. 
```
root@751685a8c148:/work/lab-3# size app_static app_dynamic
   text    data     bss     dec     hex filename
   1900     624     280    2804     af4 app_static
   1869     648     280    2797     aed app_dynamic
```
При статической компоновке код функций библиотеки включён в исполняемый файл. При динамической компоновке он находится в отдельном файле libmath_dynamic.so, подключаемом при запуске. Разница небольшая, поскольку функции короткие, а динамическое связывание требует дополнительных служебных структур

#### Этап 3. Ошибка порядка компоновки

1. Попробуйте слинковать программу, поменяв аргументы местами (библиотека указана **до** объектного файла):
   ```bash
   g++ -L. -lmath_dynamic main.o -o app_wrong_order
   ```

2. Соберите программу в правильном порядке:
   ```bash
   g++ main.o -L. -lmath_dynamic -o app_correct
   ```

**Вопросы:**
1.
```
root@751685a8c148:/work/lab-3# g++ -L. -lmath_dynamic main.o -o app_wrong_order
/usr/bin/ld: main.o: in function `main':
main.cpp:(.text+0x46): undefined reference to `get_lib_version'
/usr/bin/ld: main.cpp:(.text+0x88): undefined reference to `dot_product'
collect2: error: ld returned 1 exit status
```
Линкер обрабатывает файлы слева направо. Когда библиотека указана до main.o, в множестве неразрешённых ссылок U ещё нет её функций, поэтому в данном окружении она не сохраняется как зависимость. Затем main.o добавляется в E, его определения в D, а ссылки на функции в U. Эти ссылки остаются неразрешёнными, что приводит к undefined reference

#### Этап 4. Name mangling и `extern "C"`

Команды и выводы:
```
root@751685a8c148:/work/lab-3# g++ -c main.cpp -o main.o
root@751685a8c148:/work/lab-3# g++ main.o -L. -lmath_dynamic -o app_noextern
/usr/bin/ld: main.o: in function `main':
main.cpp:(.text+0x46): undefined reference to `get_lib_version()'
/usr/bin/ld: main.cpp:(.text+0x88): undefined reference to `dot_product(int const*, int const*, int)'
collect2: error: ld returned 1 exit status
root@751685a8c148:/work/lab-3# nm main.o | grep dot
                 U _Z11dot_productPKiS0_i
root@751685a8c148:/work/lab-3# nm libmath_dynamic.so | grep dot
0000000000001106 T dot_product
```

**Вопросы:**
1. Без extern "C" функция dot_product в C++-объекте имеет закодированное имя _Z11dot_productPKiS0_i, а get_lib_version - _Z15get_lib_versionv. В C-библиотеке имена остаются dot_product и get_lib_version. Из-за несовпадения имён возникают ошибки undefined reference
