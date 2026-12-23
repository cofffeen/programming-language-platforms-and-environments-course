# Лабораторная работа 6

## Окружение

Linux в Docker Desktop на macOS

- Docker-образ: gcc:14
- Платформа контейнера: linux/amd64
- Инструменты анализа: file и objdump
- Исследуемый файл: sus из архива crackme.zip

## Распаковка архива

Команды:
```bash
unzip crackme.zip                    
file sus
```

Вывод:
```text
sus: ELF 64-bit LSB executable, x86-64, version 1 (SYSV), dynamically linked, interpreter /lib64/ld-linux-x86-64.so.2, BuildID[sha1]=13bb296b4c5377f764ebbb9fde15b813fb25e51c, for GNU/Linux 3.2.0, not stripped
```

Файл имеет формат ELF64, архитектуру x86-64 и порядок байтов little-endian. Используется динамическая компоновка. Символы не удалены, поэтому функцию main можно исследовать по имени

## Изучение бинарника

Команды в контейнере:

```bash
objdump -d -M intel --disassemble=main sus
objdump -s -j .rodata sus
```

В main обнаружены вызовы puts() для вывода сообщений и __isoc23_scanf() для чтения ввода.

Участок чтения и проверки:
```asm
40049c: lea rax,[rbp-0x4]
4004a0: mov rsi,rax
4004a3: mov edi,0x401235
4004a8: mov eax,0x0
4004ad: call 400380 <__isoc23_scanf@plt>
4004b2: mov eax,DWORD PTR [rbp-0x4]
4004b5: cmp eax,0x72abb3c9
4004ba: jne 4004c8 <main+0x52>
```

По адресу 0x401235 в секции .rodata находится строка формата "%d\n" => программа считывает десятичное целое число в переменную по адресу rbp-0x4. После чтения число загружается в eax и сравнивается с константой 0x72abb3c9. Инструкция jne выполняет переход к сообщению об ошибке, если значения не равны. При равенстве выводится сообщение "Well done, you are a master hacker!"

## Восстановление пароля

Для успешного прохождения проверки введённое число должно равняться 0x72abb3c9. 

Константа в десятичной записи:
```bash
printf '%d\n' 0x72abb3c9
```

Найденный пароль:
```text
1923855305
```

## Проверка

Команды:
```bash
chmod +x sus
printf '%d\n' 0x72abb3c9 | ./sus
```

Вывод:
```text
Welcome to your first test!
Please input the password:
WARNING: Please input password twice
Well done, you are a master hacker!
```