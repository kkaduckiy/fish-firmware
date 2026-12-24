# Результаты
Исторические результаты, не приёмка текущей сборки:
- 0.3.0 Stage09: 100/100 virtual; restart during RUNNING не доказан.
- 0.5.0 Stage02d: 100/100 HX711 endurance.
- Stage03d: 30 мин, 1759 измерений, 350 г, unavailable=0; физический переход D отложен.
- Stage04d: FAIL 84/100, Error=3. Причина не доказана.
- Stage04d-fix01: предоставленный host log сообщает PASS (251 задержка, wrap, repeated reads, 100 simulated cycles, range/stability/validation). Не перезапускались в этом этапе. Hardware smoke и полная регрессия не подтверждены.

Новые прогоны: дата UTC, AT-ID, commit/build, fixture, результат, длительность, evidence path, причина FAIL/BLOCKED. Хранить raw logs отдельно.

Stage05b host: checked candidate arithmetic and rejection without mutation PASS (C++11 UBSan). AT-016 remains open.

Stage05c: standalone session host UBSan PASS; AT-008/016 partial evidence only. Driver integration, persistence and HIL pending. Next 05d. All blockers retained.

Stage05d: diagnostic capture implementation; 16 HX host suites PASS, target build and HIL pending. AT-008/016 remain open; no commit, all blockers retained. docs.6.
