# Лабораторная работа 1

## Окружение

Linux x86-64 в Docker.

Команды проверки:

```
uname -m
g++ --version
ld --version
```

Результат:
```
root@4260b72e72c6:/work/lab-1# uname -m
x86_64
root@4260b72e72c6:/work/lab-1# g++ --version
g++ (GCC) 14.4.0
Copyright (C) 2024 Free Software Foundation, Inc.
This is free software; see the source for copying conditions.  There is NO
warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

root@4260b72e72c6:/work/lab-1# ld --version
GNU ld (GNU Binutils for Debian) 2.44
Copyright (C) 2025 Free Software Foundation, Inc.
This program is free software; you may redistribute it under the terms of
the GNU General Public License version 3 or (at your option) a later version.
This program has absolutely no warranty.
```

## Этап 1. Препроцессинг (simple.i)

Команды:
```
g++ -E simple.cpp -o simple.i
wc -l simple.cpp simple.i
```

**Вопросы:**

1. В simple.cpp 22 строчки, в simple.i 1100 строк
2. Перед main появились объявления из <cstdio> и вложенных заголовков, а также сохранились глобальные переменные и функции. Именно раскрытие заголовков увеличило файл
3.
```
printf("Result: %d, Counter: %d, Magic: %d\n", result, global_counter, MAGIC);
```
Строка осталась внутри вызова printf в main. Препроцессор сохранил её содержимое, включая \n


## Этап 2. Компиляция и оптимизации (simple.s)

Команды:
```
g++ -S -masm=intel -O0 simple.cpp -o simple_O0.s
g++ -S -masm=intel -O2 simple.cpp -o simple_O2.s

wc -lc simple_O0.s simple_O2.s
```

**Вопросы:**
4. В simple_O0.s 2247 байт, в simple_O2.s 1439. Оптимизация в 1,56 раза
5. 
```
_Z6squarei:
.LFB3:
	.cfi_startproc
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	mov	DWORD PTR [rbp-4], edi
	mov	eax, DWORD PTR [rbp-4]
	imul	eax, eax
	pop	rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE3:
	.size	_Z6squarei, .-_Z6squarei
	.globl	_Z14sum_of_squaresii
	.type	_Z14sum_of_squaresii, @function
```
Умножение выполняет инструкция imul eax, eax. Значение регистра eax умножается само на себя, результат сохраняется в eax. Метка _Z6squarei соответствует функции square(int), её имя закодировано по правилам C++ name mangling
6. 
```
main:
.LFB6:
	.cfi_startproc
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	sub	rsp, 16
	mov	esi, 4
	mov	edi, 3
	call	_Z14sum_of_squaresii
	mov	DWORD PTR [rbp-4], eax
	call	_Z12bump_counterv
	mov	edx, DWORD PTR global_counter[rip]
	mov	eax, DWORD PTR [rbp-4]
	mov	ecx, 42
	mov	esi, eax
	mov	edi, OFFSET FLAT:.LC0
	mov	eax, 0
	call	printf
	mov	eax, 0
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6:
	.size	main, .-main
	.ident	"GCC: (GNU) 14.4.0"
	.section	.note.GNU-stack,"",@progbits
```
Первый аргумент 3 передаётся через регистр edi, второй 4 через esi. Это соответствует соглашению вызовов System V AMD64, используемому в Linux x86-64. Возвращаемое целочисленное значение поступает в eax
```
mov	esi, 4
mov	edi, 3
call	_Z14sum_of_squaresii
```
7. 
```
_Z6squarei:
.LFB15:
	.cfi_startproc
	imul	edi, edi
	mov	eax, edi
	ret
	.cfi_endproc
.LFE15:
	.size	_Z6squarei, .-_Z6squarei
	.p2align 4
	.globl	_Z14sum_of_squaresii
	.type	_Z14sum_of_squaresii, @function
```
```
main:
.LFB18:
	.cfi_startproc
	sub	rsp, 8
	.cfi_def_cfa_offset 16
	mov	eax, DWORD PTR global_counter[rip]
	mov	ecx, 42
	mov	esi, 25
	mov	edi, OFFSET FLAT:.LC0
	lea	edx, [rax+1]
	xor	eax, eax
	mov	DWORD PTR global_counter[rip], edx
	call	printf
	xor	eax, eax
	add	rsp, 8
	.cfi_def_cfa_offset 8
	ret
	.cfi_endproc
.LFE18:
	.size	main, .-main
	.globl	global_counter
	.bss
	.align 4
	.type	global_counter, @object
	.size	global_counter, 4
global_counter:
	.zero	4
	.ident	"GCC: (GNU) 14.4.0"
	.section	.note.GNU-stack,"",@progbits
```
При -O2 отдельное определение square не исчезло, поскольку функция имеет внешнее связывание и может вызываться из других единиц трансляции. В sum_of_squares вызовы square заменены непосредственными инструкциями умножения. В main вычисление sum_of_squares(3, 4) полностью заменено константой 25, что видно по инструкции mov esi, 25

## Этап 3. Ассемблирование в объектный файл

**Подсказка:**
```bash
g++ -c simple.cpp -o simple.o
nm simple.o
size simple.o
```

**Вопросы:**
8. Потому что она объявлена как константа
9. 
```
root@4260b72e72c6:/work/lab-1# size simple.o
   text    data     bss     dec     hex filename
    347       0       4     351     15f simple.o
```
Больше всего места занимает группа text, потому что программа содержит несколько функций, строковый литерал и служебные данные

## Этап 4. Компоновка и запуск

Команды
```
g++ simple.o -o simple
./simple
```

**Вопросы:**
10. 
```
root@4260b72e72c6:/work/lab-1# ./simple
Result: 25, Counter: 1, Magic: 42
```

## Задача B. Наследие

В файле legacy.c была ошибка в объявлении переменной, поэтому нужно было заменить `P(R,n)=128` на `P(R,F) n=128`, чтобы явно указать тип int

Макросы раскрыты командой:
```bash
gcc -E -P legacy.c -o legacy_expanded.c
```

Ожидаемые значения закодированы количеством вложенных вызовов z(), создающих узлы связного списка. Скрипт solve.py подсчитывает эти вызовы и обращает преобразования входных символов

**Команды**

```bash
gcc -std=c17 -O0 legacy.c -o legacy
gcc -E -P legacy.c -o legacy_expanded.c
python3 solve.py
```

**Результат**

```text
flag{i_considered_giving_only_the_binary_24412707}
```

**Проверка**

```bash
printf '%s\n' 'flag{i_considered_giving_only_the_binary_24412707}' | ./legacy
echo $?
```

```text
0
```
