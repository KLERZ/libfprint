# libfprint для FPC A921 на Linux

Драйвер сканера отпечатков **Fingerprint Cards `10a5:a921`** для работы с
`fprintd`. На HONOR DRA-XX под Arch Linux проверены чтение отпечатка и
сравнение с шаблоном. Windows, Wine и DLL производителя для работы не нужны.

Этот форк унаследовал [драйвер FPC A921](libfprint/drivers/fpc_a921.c)
из [vasilews/libfprint, ревизия `35af2e2`](https://github.com/vasilews/libfprint/tree/35af2e2e5db1c86e2d6b2a06b36046b5e0ddfcad).
Исходный проект библиотеки — [libfprint на freedesktop.org](https://gitlab.freedesktop.org/libfprint/libfprint).

## Что добавлено в этом форке

- [Сборка пакета Arch Linux](packaging/arch/PKGBUILD) для установки и удаления через pacman.
- Поддержка OpenCV 5 с сохранением сборки через OpenCV 4.
- [Утилита проверки](examples/a921-check.c) для тестирования TLS и сравнения отпечатка
  до установки библиотеки в систему. Шаблон остаётся в памяти процесса.
- Проверка генерации идентификатора сеанса. Драйвер больше не выводит этот
  идентификатор и байты исходящих USB-пакетов в свой отладочный журнал.
- [Модульный тест сравнения](tests/test-a921-match.c) на синтетической текстуре.

## Совместимость

| Параметр | Проверенная конфигурация |
| --- | --- |
| Ноутбук | HONOR DRA-XX |
| USB VID:PID | `10a5:a921` |
| Сенсор | Семейство FPC1260, HWID `0x0331` |
| Прошивка | `024.26.0.39` |
| Система | Arch Linux, x86_64 |
| Библиотеки | libfprint 1.94.9, OpenCV 5.1.0, OpenSSL 4.1.1 |
| Служба | fprintd 1.94.5 |

Проверьте USB ID командой `lsusb -d 10a5:a921`. В Arch Linux утилита
входит в пакет `usbutils`. При пустом выводе сначала уточните модель
сканера через `lsusb`. Устройства с другими USB ID здесь не проверялись.

## Быстрый старт на Arch Linux

Склонируйте [KLERZ/libfprint](https://github.com/KLERZ/libfprint) и перейдите
в корень проекта. Если у вас уже есть клон, откройте каталог с
`meson.build` и `check-a921.sh`.

```bash
git clone https://github.com/KLERZ/libfprint.git libfprint-a921
cd libfprint-a921
```

### 1. Проверка без системной установки

Этот шаг можно пропустить, если вы сразу хотите установить пакет.
Для локальной проверки соберите библиотеку только с драйвером A921.

```bash
sudo pacman -S --needed base-devel meson ninja glib2-devel libgusb opencv openssl acl
meson setup _build/a921 -Ddrivers=fpc_a921 -Ddoc=false -Dintrospection=false -Dinstalled-tests=false
meson compile -C _build/a921
meson test -C _build/a921 --suite unit-tests
```

Запускайте скрипт от обычного пользователя. Для временного доступа к
USB-устройству он может запросить пароль через `sudo`. При открытии
драйвер сбрасывает USB-устройство и передаёт ему сеансовый ключ.

```bash
./check-a921.sh --verify
```

Приложите один палец десять раз. Между касаниями полностью убирайте его
и немного меняйте положение. После `Enroll OK` приложите тот же палец ещё
раз. При успехе появятся `Verify MATCH` и `CLOSE OK`. Для проверки только
TLS без касания используйте `./check-a921.sh --open`.

### 2. Установка через pacman

Пакет `libfprint-fpc-a921-local` **заменяет системную libfprint** и включает
стандартный набор драйверов этого форка. Проверьте [PKGBUILD](packaging/arch/PKGBUILD)
и предложенные pacman изменения. Выполняйте `makepkg` от обычного пользователя.

```bash
sudo pacman -S --needed base-devel
mkdir -p _build/arch
cp packaging/arch/PKGBUILD _build/arch/
(cd _build/arch && makepkg --syncdeps --install)
sudo pacman -S --needed fprintd
sudo systemctl restart fprintd.service
```

### 3. Регистрация и проверка через fprintd

Запустите команды **без sudo**. По умолчанию `fprintd-enroll` регистрирует
правый указательный палец. На этом этапе [fprintd](https://man.archlinux.org/man/fprintd.1)
сохраняет шаблон для текущего пользователя в `/var/lib/fprint/`.

```bash
fprintd-enroll
fprintd-list "$USER"
fprintd-verify
```

Повторите `fprintd-verify` с незарегистрированным пальцем. Смотрите на
[статус проверки](https://fprint.freedesktop.org/fprintd-dev/Device.html).

| Результат | Значение |
| --- | --- |
| `verify-match` | Отпечаток совпал с зарегистрированным |
| `verify-no-match` | Сканер прочитал палец, совпадения нет |
| `(done)` | Проверка завершена при любом из этих двух результатов |

> [!IMPORTANT]
> Проверка на одном устройстве не даёт оценки частоты ложных совпадений.
> Если незарегистрированный палец получает `verify-match`, не используйте
> этот драйвер для входа в систему или `sudo`. Инструкция не меняет PAM.
> Сохраните возможность входа по паролю.

## Поддержка

- [Диагностика, пересборка и возврат к штатной библиотеке](A921-ARCH.md)
- [Инструкция исходного форка для Ubuntu 22.04](https://github.com/vasilews/libfprint/blob/35af2e2e5db1c86e2d6b2a06b36046b5e0ddfcad/README.md)
  — сборку на Ubuntu здесь не проверяли.
- [Документация проекта fprint](https://fprint.freedesktop.org/)

Для отчёта об ошибке укажите дистрибутив, USB ID, версию прошивки, команду
и текст ошибки. Не прикладывайте изображения пальцев, шаблоны, ключи или
дампы USB-трафика.

## Лицензия

[GNU LGPL 2.1 или более поздняя версия](COPYING). Список авторов
исходного проекта приведён в [AUTHORS](AUTHORS).
