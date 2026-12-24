# Регламент тестирования
Ручные проверки суммарно ≤15 минут на этап. Длительные проверки DEFERRED_TO_AUTOTEST с AT-ID; не PASS. Host и HIL разделять. Автоматизация не заменяет измерение физических сигналов. Мотор отключён до аппаратного допуска.

Жизненный цикл реализации: BACKLOG → IMPLEMENTING → READY. Результат отдельного прогона: NOT_RUN/RUNNING/PASS/FAIL/BLOCKED/CANCELLED. PASS привязан к build и конфигурации, не переносится автоматически. Не закрывать safety gate без evidence.

Runner: таймауты, эксклюзивная блокировка устройства, allowlist команд, безопасная отмена, raw logs, JSON/JUnit/Allure. Не расширять telemetry-only MQTT ACL ради тестов; транспорт HTTP/Serial согласовать в autotest. Не хранить пароли и ключи. Физические сценарии без fixture BLOCKED.
