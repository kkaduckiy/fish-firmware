# FWDA-00 · Аудит автоматизации Firmware для Enterprise 0.17.0

**Итог G0 для FWDA** — сверка L0 завершена. Принятие границ испытаний владельцем и согласование контракта G1 открыты. Код, рабочие профили, статусы исходных матриц и допуски не менялись. FWDA-01 не начат.

## Срез и результаты

Идентификатор проверки `FWDA-00-20261229-579fc8acd`, Ubuntu mf.local, 29.12.2026 UTC. На момент проверки Git в обеих копиях чистый. Корень для относительных путей — `/home/mappex/fish/firmware-0170-import`. Для Enterprise использована соседняя копия `enterprise-0170-import`.

| Объект | Факт | Оценка в рамках аудита |
|---|---|---|
| Firmware | docs/0170-firmware, `579fc8acd68556b39a8b1e84c23b7c911828fa98`, база d0abdc9fd, 0.5.0 этап 06c | Изменения последнего коммита только в docs и openspec. FWD и FWDA — отдельные proposals. |
| Enterprise | docs/0170-enterprise, `017ec5bf6537983b5a3ec76a1b32f75954a9bac1`, VERSION 0.16.0, база 5b378e5 | В docs/firmware/CURRENT_STATE.md упомянута старая Enterprise 0.14.0. Для интеграции брать проверенное дерево. Программная приёмка 0.16.0 ограничена стендом. |
| FWDA-R01 / S01 / FWD-TC-01 / FWDA-EX-01-L0 | PASS для инвентаризации Git, среды и пробелов | Сборка, реальные модули и совместимость не проверялись. |
| FWDA-R01 / S02 / FWD-TC-02 / FWDA-EX-02-L0 | PASS для сверки источников и идентификаторов | Файлы docs/openspec по содержимому совпадают с ZIP за вычетом исключённых журналов. Контракт и предыдущая квалификация не перенесены как PASS. |
| OpenSpec 2.4.1 | `fw-enterprise-0170-autotest` valid, `--all --strict --no-interactive` 15/15 | AGENTS.fish.md, openspec/docs/workflow.md и baseline-0.2.0.md. Отсутствуют отслеживаемые AGENTS.md. Один активный релиз. |
| FWC / FWAT | В Ubuntu Firmware Git нет совпадений по путям 0160 и 0.16.0. Источники проверены по вложенным ZIP | Внешний Windows worktree импорта не является принятой веткой. Исполнение FWC/FWAT не подтверждено. |
| FWDA-01 | WAIT | Нужны решение по FWD-00, согласованный G1, доступная среда и отдельное согласие. |

Проверки L0 записаны здесь отдельно. На момент аудита исходная execution-matrix.csv содержала 70 NOT_RUN, включая две строки аудита, и 7 BLOCKED. Оставшиеся после двух L0 проверки — 68 без нового результата и 7 L5 с блокировкой (05, 07, 08, 13, 25, 26, 32). Для запуска L0 не нужны бинарные образы, seed, MQTT, контейнеры, JUnit или Allure. Метрики времени прогона не снимались.

### Происхождение и покрытие

База таблиц — `docs/firmware/autotest/enterprise-0.17.0/`, продукт — `docs/firmware/enterprise-0.17.0/`. Два манифеста 0.17.0 проверены по SHA-256 вложенных архивов.

| Источник | SHA-256 |
|---|---|
| FWD 0.17.0 | f9cc7ed2a867c2f1ffb0131416bf78ff207c11b20d56d0b5e87ba68fb773f2a4 |
| Enterprise 0.17.0 | f1830aeb1b7cb7881a2b3dd7b421d06191a3b7dfd6dd806259049fe8c344e0b1 |
| FWC 0.16.0 | d1dac7095a1cc4aa69775f2248cdeb518ecf7e30d06cb67df251c443bcb85e13 |
| FWAT 0.16.0 | 6451354506e7275c189818f46a897b458d2efd7a44df5785f4c097a9e26a63de |

В семи CSV первые ключи уникальны. Сопоставлены 32 исходных теста с Given/When/Then и всеми 77 строками исполнения, 11 AC по ID, 22 CMP с классом свидетельств, решением и физическим допуском. Девять INT и восемь процессных требований учтены. Внутренние ссылки TC, EX, AC, CMP, AT разрешились. В документах обнаружены все 67 уникальных ссылок ONB и 28 FWC. Это проверка наличия идентификаторов, семантическое соответствие проверяется на G1. Контрольный отсутствующий FWD-TC-99 не найден.

## Реальные возможности и пробелы

- `fish/tests/run-regression.sh` использует host-reference и компиляцию C++11 с -Werror. Есть 27 файлов *_test.cpp. В fish/hil — 12 test_*.py, runner.py, virtual_hil.py, virtual_regression_host.cpp, Taskfile.yml. Переиспользовать host/virtual после проверки изоляции. Не вызывать smoke, regression или сетевые режимы Taskfile на реальном устройстве. В fish/hil/evidence.py есть JUnit XML и Allure JSON. Сохранить их историю.
- Python 3.10.12, g++ 11.4.0, Docker CLI 29.1.3, Compose 2.40.3. Команды python3 -m platformio --version и python3 -m pytest --version вернули No module named. В PATH отсутствуют pio, platformio, pytest, mosquitto, allure. Другие изолированные окружения и доступность Docker daemon не подтверждались. Требуется воспроизводимая среда с закреплёнными версиями. L2 build BLOCKED в проверенной среде.
- `platformio_override.ini:4–11` задаёт fish-esp8266-ttgo-t12 на tasmota-display, esp8266_4M2M, LittleFS, 80/40 MHz. Метка 0.2.0 в комментарии историческая. Для TTGO T12 ESP8266 v1.4 / Tasmota 16.1.0 отличать единственный исполнительный POWER1 от POWER2 OLED. Не приписывать профили Sonoff и неизвестным устройствам без подтверждения. Наличие LittleFS не доказывает реализацию версионного хранилища identity. Ветки плана MQTT 0.8 и persistence 0.10 требуют сверки с FWD.
- `tasmota/tasmota_xdrv_driver/xdrv_97_fish.ino` и fish_*.h дают опору для тестов ядра, защиты и виртуального исполнения. Не подтверждены утверждённые профили native discovery, сериализатор, миграция identity, exact FullTopic/ACL или общий namespace G1. Legacy STATE/SENSOR — кандидаты для пассивной проверки при подтверждённом месте в FullTopic. INFO/LWT сами по себе не разрешают регистрацию или команды.

### Исторические результаты и риски

Сверены `docs/firmware/autotest/{BACKLOG,TEST_MATRIX,TEST_RESULTS,STAGE08A}.md`. Все AT-001…022 совпадают с историческими строками existing-at-links.csv, новых номеров в BACKLOG нет. В таблице для текущего build PENDING, ниже есть частичные результаты прошлых этапов. AT-006 имеет приёмку сценария Stage07c. Stage08a сообщает 108 host PASS, AT-007 HIL NOT_RUN. В fish/hil/network_baseline.py:36 mqtt_live, tls и dns остаются NOT_VERIFIED. AT-012/017 также не подтверждены. Stage06b — 18 HX host suites и 3072 комбинации классификатора согласно журналу. AT-001/002/003/016 открыты. Это результаты прежних запусков.

По `docs/firmware/BLOCKERS.md` и `openspec/docs/blockers.md` действуют следующие ограничения.

- HW-07 / FISH-FW-DEF-001 (AT-009) — P0 GPIO2. Физическая активация запрещена. HW-08/AT-011 — STOP и interlock. HW-05/021 и HW-06/016 — разводка и калибровка. HW-01…04 и 11 сохраняют только прежнее ограниченное подтверждение, HW-04 не закрывает весь диапазон.
- FISH-FW-DEF-002/AT-007 Exception29, DEF-003/014 HX711 init, DEF-004/001…003 Error3 остаются открытыми. HW-09/005,007,012 — TLS и reconnect. HW-10/013 — восстановление и потеря питания. CFG-01, NET-01/017 требуют подтверждения конфигурации, ACL и DNS. FISH-DEF-MQTT-001/018 сверять с серверным evidence отдельно, Firmware-реестр автоматически не закрывать.

## Предлагаемые решения для согласования

```mermaid
flowchart LR
  FWD[Продукт FWD] --> L0[Сверка исходников и матриц]
  AT[Реестр AT] --> L0
  L0 --> G{Решение G1}
  G -->|После допуска| H[Host L1 и сборка L2]
  H --> B[Изолированный брокер L3]
  B --> E[Enterprise L4]
  G -->|Нет аппаратного допуска| X[L5 BLOCKED]
```

1. FWD и ENT должны подписать версии topic/payload/identity, таймеры, максимальные размеры и профили. На G1 согласовать положительную TTGO и отдельные legacy, unknown, Sonoff, malformed, oversize и privacy fixtures. Для каждого — исходник, SHA, ожидаемые поля и запреты. Не смешивать синтетический и фактический сериализаторы.
2. Назначить run ID, профиль и изолированный namespace, запретить выход к production и HIL. Для отрицательных проверок подтверждать работоспособность захвата положительным контролем. На L3 нужны отдельные TLS/ACL и доказательство разрешённых и запрещённых маршрутов. Для L4 — реальные согласованные SHA Enterprise и Firmware. INT сопоставить с EIT по одному общему прогону.
3. Дефекты runtime направлять FWD, серверные ENT, интеграционные EIT, дефекты harness FWDA. P0 останавливает этап. Передать вход, SHA, ожидаемое и фактическое поведение, минимальное воспроизведение и очищенные логи. Архивация и переход к 01 требуют отдельного решения.

## Ручное воспроизведение L0 на исходном worktree, до 15 минут

Сначала проверить SHA и отсутствие незапланированных изменений. Если рабочая копия уже сменила ревизию, не восстанавливать её через reset. Для проверки требуется исходная пара импортов. В автономной копии пути к ZIP и Enterprise могут отличаться. Следующие команды используют только чтение.

```bash
cd /home/mappex/fish/firmware-0170-import
git status -sb
git rev-parse HEAD
git -C ../enterprise-0170-import rev-parse HEAD
git diff --name-only HEAD^ HEAD | cut -d/ -f1 | sort -u
OPENSPEC_TELEMETRY=0 ~/.local/bin/openspec validate fw-enterprise-0170-autotest --strict
OPENSPEC_TELEMETRY=0 ~/.local/bin/openspec validate --all --strict --no-interactive
python3 -B - <<'PY'
from pathlib import Path
import csv,collections,re,zipfile,hashlib,json
from io import BytesIO
a=Path('docs/firmware/autotest/enterprise-0.17.0')
b=Path('docs/firmware/enterprise-0.17.0')
def rows(f):return list(csv.reader(f.read_text(encoding='utf-8-sig').splitlines(),delimiter=';'))[1:]
def ids(f):return {r[0] for r in rows(f)}
for p in sorted(Path('../release/fish-0.17.0').glob('fish-firm*.zip')):
 z=zipfile.ZipFile(p); manifest=json.loads(z.read(p.stem+'/manifest.json'))
 for x in manifest.get('sources') or [manifest['source_product_archive']]:
  payload=z.read(p.stem+'/'+x['path'])
  assert hashlib.sha256(payload).hexdigest()==x['sha256']
  print(x['path'],x['sha256'])
 for k in z.namelist():
  rel=k.removeprefix(p.stem+'/')
  if rel.startswith(('docs/','openspec/')) and not rel.endswith(('.log','/')):assert Path(rel).read_bytes()==z.read(k),rel
t=a/'test-matrix.csv';e=a/'execution-matrix.csv'
for f,g in [('test-matrix','test-cases'),('acceptance-matrix','acceptance-matrix'),('compatibility-evidence-matrix','compatibility-matrix')]:
 assert ids(a/(f+'.csv'))==ids(b/(g+'.csv'))
for s,d in zip(rows(t),rows(b/'test-cases.csv')):
 assert s[:8]==[d[i] for i in (0,2,1,3,4,5,6,7)],s[0]
 assert set(re.findall('FWDA-EX-..-L.',s[11]))=={r[0] for r in rows(e) if r[1]==s[0]}
for s,d in zip(rows(a/'compatibility-evidence-matrix.csv'),rows(b/'compatibility-matrix.csv')):
 assert s[:7]==[d[i] for i in (0,1,2,3,4,6,5)] and s[10]==d[7],s[0]
for r in rows(e):assert r[1] in ids(t) and r[4] in ids(a/'traceability.csv')
assert ids(a/'existing-at-links.csv')==set(re.findall(r'AT-\d{3}',(a.parent/'BACKLOG.md').read_text()))
assert all(r[1] in (a.parent/'BACKLOG.md').read_text().splitlines() for r in rows(a/'existing-at-links.csv'))
print('PASS',collections.Counter(r[11] for r in rows(e)))
print([[r[0],r[11]] for r in rows(e) if r[6]=='L5'])
def payload(src):return '\n'.join(f.read_text(encoding='utf-8-sig') for f in src.rglob('*') if f.suffix in ('.csv','.md'))
s=payload(a); ent=payload(Path('../enterprise-0170-import/docs/releases/0.17.0'))
t0=zipfile.ZipFile(next(Path('../release/fish-0.17.0').glob('fish-firm*0.17.0-openspec*.zip')))
fwc=''
for k in t0.namelist():
 if '0.16.0' in k and k.endswith('.zip'):
  ref=zipfile.ZipFile(BytesIO(t0.read(k)))
  fwc+='\n'.join(ref.read(i).decode('utf-8-sig') for i in ref.namelist() if '/docs/' in i and i.endswith(('.csv','.md')))
for pat,target in [(r'ONB-\d{2}\.R\d{2}|FISH-TC-ONB-\d{3}',ent),(r'FWC-R\d{2}|FWC-TC-\d{2}',fwc)]:
 links=set(re.findall(pat,s))
 print(len(links),links-set(re.findall(pat,target)))
for f in a.glob('*.csv'):
 assert len(ids(f))==len(rows(f))
 for p,source in [('FWD-TC-',t),('FWDA-EX-',e),('FWD-AC-',a/'acceptance-matrix.csv'),('FWD-CMP-',a/'compatibility-evidence-matrix.csv'),('AT-',a/'existing-at-links.csv')]:
  missing=set(re.findall(p+{'AT-':r'\d{3}','FWDA-EX-':r'\d{2}-L\d'}.get(p,r'\d{2}'),f.read_text()))-ids(source)
  if missing:print(f,missing)
print('negative', 'FWD-TC-99' not in ids(t))
PY
```

Ожидание — только docs и openspec, valid, 15/15, PASS Counter с 70/7, две пустые разности set(), никаких сообщений об отсутствующих ссылках и negative True. При AssertionError либо расхождении списка остановиться и зафиксировать исходные файлы и SHA. Откат runtime и очистка стенда не требуются. Для патча отчёта проверить git apply --check на чистой исходной ревизии, без применения к уже обновлённой ветке.
