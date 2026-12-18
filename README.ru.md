# libfprint для FPC A921

[English](README.md) · **Русский** · [Релизы](https://github.com/KLERZ/libfprint/releases) · [Сборки](https://github.com/KLERZ/libfprint/actions/workflows/release.yml)

Драйвер сканера **Fingerprint Cards `10a5:a921`** для Linux работает с
`fprintd`. Он устанавливает TLS-соединение с датчиком и сравнивает
отпечатки на компьютере с помощью OpenCV. Windows, Wine и DLL производителя
для работы не нужны.

[Драйвер A921](libfprint/drivers/fpc_a921.c) взят из
[vasilews/libfprint, ревизия 35af2e2](https://github.com/vasilews/libfprint/tree/35af2e2e5db1c86e2d6b2a06b36046b5e0ddfcad).
Исходный проект — [libfprint](https://gitlab.freedesktop.org/libfprint/libfprint).
Здесь добавлены сборка пакетов, поддержка OpenCV 5 с сохранением поддержки
OpenCV 4, утилита проверки в памяти и [тест сравнения](tests/test-a921-match.c).
Драйвер проверяет генерацию идентификатора сеанса и больше не выводит
сам идентификатор и байты исходящих USB-пакетов в свой отладочный журнал.

Теперь драйвер учитывает только признаки, которые лучше всего совпали
друг с другом в обоих направлениях. Формат шаблонов сохранился. Перед
обновлением можно проверить два пальца в памяти процесса.

## Проверка устройства

```bash
lsusb -d 10a5:a921
```

Если вывода нет, уточните USB ID командой `lsusb` из пакета `usbutils`.
Другие идентификаторы и версии прошивки здесь не проверялись.

| Параметр | Проверенная конфигурация |
| --- | --- |
| Ноутбук | HONOR DRA-XX, Arch Linux x86_64 |
| Сенсор | Семейство FPC1260, HWID `0x0331`, прошивка `024.26.0.39` |
| ПО | libfprint 1.94.9, OpenCV 5.1.0, OpenSSL 4.1.1, fprintd 1.94.5 |
| Результат | TLS, регистрация за десять касаний, совпадение и отказ при проверке |

При двустороннем сравнении с порогом 12 сканер принял все три касания
зарегистрированного пальца (22, 54, 19) и отклонил все три касания другого
пальца (0, 2, 0). Проверка в памяти на двух пальцах и одном устройстве
не даёт оценки частоты ложных совпадений.

На физическом сканере проверена только Arch Linux. Автоматические
проверки пакетов других дистрибутивов выполняются без сканера.

## Установка из релиза

В разделе [Releases](https://github.com/KLERZ/libfprint/releases) скачайте
файл для **своего дистрибутива и его версии**, а также `SHA256SUMS`.
В таблице перечислены цели сборки. Доступные файлы смотрите в конкретном
релизе. Все готовые пакеты предназначены для x86_64.

| Система | Файл релиза | Установка |
| --- | --- | --- |
| Arch Linux | `*.pkg.tar.zst` | [pacman](#arch-linux) |
| Debian 12 / 13 | `*+debian12_amd64.deb` или `*+debian13_amd64.deb` | [APT](#debian-ubuntu-и-fedora) |
| Ubuntu 24.04 / 26.04 | `*+ubuntu24.04_amd64.deb` или `*+ubuntu26.04_amd64.deb` | [APT](#debian-ubuntu-и-fedora) |
| Fedora 44 | `*.fc44.x86_64.rpm` | [DNF](#debian-ubuntu-и-fedora) |
| Void Linux с glibc | `*.x86_64.xbps` | [XBPS](#void-linux) |
| Nix / NixOS | `*.nix-export.zst` и `*-source.tar.gz` | [Nix](#nix-и-nixos) |
| Другие системы Linux | `*-source.tar.gz` | [Сборка из исходников](#сборка-из-исходников) |

Выделите под релиз отдельный каталог. Запустите в нём команду ниже
и убедитесь, что для **каждого нужного файла** выведено `OK`.
Контрольные суммы помогают обнаружить повреждение при загрузке.
Устанавливайте пакеты только из источника, которому доверяете.

```bash
sha256sum --check --ignore-missing SHA256SUMS
```

### Arch Linux

[Пакет Arch](packaging/arch/PKGBUILD) заменяет системную `libfprint`
стандартным набором драйверов этого форка. Проверьте изменения,
предложенные pacman.

```bash
sudo pacman -U ./libfprint-fpc-a921-local-*.pkg.tar.zst
sudo pacman -S --needed fprintd
sudo systemctl restart fprintd.service
```

Для отката выполните `sudo pacman -S libfprint` и перезапустите службу.
После смены ABI OpenCV или OpenSSL может потребоваться пересборка.
Подробнее об этом и диагностике см. в [руководстве для Arch](A921-ARCH.md).

### Debian, Ubuntu и Fedora

Эти пакеты устанавливают отдельную библиотеку и дополнение к настройкам
`fprintd.service` в systemd. Другие программы сохраняют штатную библиотеку.
Служба использует набор драйверов форка, что может повлиять на другие
сканеры. Выберите **одну** команду установки.

```bash
# Debian или Ubuntu
sudo apt install ./libfprint-fpc-a921_*_amd64.deb
```

```bash
# Fedora
sudo dnf install ./libfprint-fpc-a921-*.fc44.x86_64.rpm
```

После установки или удаления перечитайте настройки systemd и перезапустите
службу. Для удаления используйте `sudo apt remove libfprint-fpc-a921`
или `sudo dnf remove libfprint-fpc-a921`.

```bash
sudo systemctl daemon-reload
sudo systemctl restart fprintd.service
```

### Void Linux

Поддерживается вариант с glibc. Пакет заменяет штатную `libfprint`.
Соберите локальный индекс в отдельном каталоге, где лежит только
скачанный пакет XBPS. Сначала установите `fprintd` и проверьте
предложенные изменения.

```bash
sudo xbps-install -S fprintd
xbps-rindex -a "$PWD"/libfprint-*.x86_64.xbps
sudo xbps-install -R "$PWD" libfprint
```

Перед проверкой дождитесь завершения уже запущенного процесса `fprintd`.
Чтобы вернуть версию дистрибутива, выполните `sudo xbps-install -Sf libfprint`
без локального репозитория. При обновлении системы штатный пакет может
заменить версию форка.

### Nix и NixOS

[Flake](flake.nix) предоставляет `libfprint`, собранный с ней `fprintd`
и модуль NixOS. Для готовой сборки скачайте также архив исходников
той же версии с файлом `flake.lock`. Импорт в Nix store включает все
зависимости и требует доверия к издателю. Для сборки из исходников
пропустите первую команду.

```bash
zstd -dc libfprint-a921-*-x86_64-linux.nix-export.zst | sudo nix-store --import
tar -xzf libfprint-a921-*-source.tar.gz
cd libfprint-a921-1.94.9.2
nix build .#fprintd
```

В конфигурации NixOS с flakes подключите исходники как вход `a921`
и добавьте `a921.nixosModules.default` в список модулей системы.
Модуль выбирает пакет службы. Включение службы и политика PAM остаются
в конфигурации системы. Проверьте настройки аутентификации NixOS
до включения `services.fprintd`. Для отката уберите модуль и пересоберите систему.

## Регистрация и проверка

Запускайте команды от своего пользователя. По умолчанию
[fprintd](https://man.archlinux.org/man/fprintd.1) сохраняет шаблон
в `/var/lib/fprint/` и регистрирует правый указательный палец.
Между касаниями полностью убирайте палец и немного меняйте его положение.

```bash
fprintd-enroll
fprintd-list "$USER"
fprintd-verify
```

Повторите `fprintd-verify` с незарегистрированным пальцем. В
[результате проверки](https://fprint.freedesktop.org/fprintd-dev/Device.html)
`verify-match` означает совпадение, `verify-no-match` — отказ.
`(done)` означает завершение проверки в обоих случаях.

> [!IMPORTANT]
> Проверка на одном устройстве не даёт оценки частоты ложных совпадений.
> Если незарегистрированный палец получает `verify-match`, не включайте
> вход по отпечатку и подтверждение команд sudo отпечатком.
> Сохраните возможность входа по паролю.

## Сборка из исходников

Склонируйте проект или распакуйте архив исходников. Понадобятся Meson,
Ninja, pkg-config, компиляторы C и C++ и пакеты разработки GLib,
GUsb, OpenSSL 3+ и OpenCV 4 или 5. Названия пакетов для разных систем
приведены в [сценарии сборки](packaging/native.sh).

```bash
git clone https://github.com/KLERZ/libfprint.git libfprint-a921
cd libfprint-a921
```

Чтобы проверить сканер без системной установки и сохранения шаблона
на диск, выполните команды в корне проекта.

```bash
meson setup _build/a921 -Ddrivers=fpc_a921 -Ddoc=false -Dintrospection=false -Dinstalled-tests=false
meson compile -C _build/a921
meson test -C _build/a921 --suite unit-tests
./check-a921.sh --compare
```

В режиме `--compare` зарегистрируйте один палец за десять касаний.
Полностью убирайте палец и ждите подсказки. На `OTHER` прикладывайте
другой палец, на `ENROLLED` — зарегистрированный. Ожидаемый результат
после трёх проверок каждого пальца — `Enrolled accepted 3/3, other rejected 3/3`.
Запросы повторного касания из-за качества кадра не входят в счёт.
Этой проверки недостаточно для оценки частоты ложных совпадений.

Запускайте скрипт без sudo. Для временного доступа к USB он может
вызвать `sudo setfacl` из пакета `acl`. При открытии драйвер сбрасывает
USB-устройство и передаёт сеансовый ключ. Чтобы проверить только TLS,
используйте `--open`. В режиме `--verify` приложите один палец десять раз
и ещё раз после `Enroll OK`. При успехе появятся `Verify MATCH` и `CLOSE OK`.

## Выпуск пакетов и поддержка

[Инструкция для сборки и публикации](packaging/README.md) описывает
сборку пакетов и GitHub Actions. В [отчёте об ошибке](https://github.com/KLERZ/libfprint/issues)
укажите дистрибутив, USB ID, прошивку, команду и текст ошибки.
Не публикуйте изображения пальцев, шаблоны, ключи или дампы USB.

[GNU LGPL 2.1 или более поздняя версия](COPYING) · [Авторы](AUTHORS) · [Документация fprint](https://fprint.freedesktop.org/)
