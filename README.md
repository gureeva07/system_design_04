# ДЗ №4 — Проектирование и работа с MongoDB
## Вариант 1: Социальная сеть Facebook

**Автор:** Гуреева Алина, М8О-102СВ-25

---

## Архитектура хранилища

В проекте используются **две базы данных**:

| База данных | Что хранит |
|-------------|-----------|
| PostgreSQL  | Пользователи (логин, хэш пароля) - для авторизации и сессий |
| MongoDB     | Профили пользователей для поиска, посты на стене, сообщения чата |


## Коллекции MongoDB

| Коллекция      | Описание                          | Документов в тестах |
|----------------|-----------------------------------|---------------------|
| `users`        | Профили пользователей для поиска  | 12 |
| `wall_posts`   | Записи на стене                   | 12 |
| `chat_messages`| Личные сообщения между пользователями | 12 |



## Запуск

### 1. Запустить всё одной командой

```bash
docker-compose up --build
```

### 2. Остановить

```bash
docker-compose down
```


## Подключение к базам данных

### MongoDB

```bash
# Подключиться к MongoDB внутри контейнера
docker exec -it service_template-mongodb-1 mongosh

# Переключиться на нужную базу
use social_network

# Посмотреть коллекции
show collections

# Посмотреть все документы в коллекции users
db.users.find()
```

### PostgreSQL

```bash
# Подключиться к PostgreSQL внутри контейнера
docker exec -it service_template-postgres-1 psql -U social_user -d social_network

# Посмотреть таблицы
\dt

# Посмотреть пользователей
SELECT * FROM users;
```

---

## Загрузка тестовых данных и скриптов

После запуска контейнеров скрипты выполняются через mongosh.

### Загрузить тестовые данные

```bash
docker cp data.js service_template-mongodb-1:/data.js
docker exec service_template-mongodb-1 mongosh /data.js
```

### Выполнить CRUD-запросы

```bash
docker cp queries.js service_template-mongodb-1:/queries.js
docker exec service_template-mongodb-1 mongosh /queries.js
```

### Применить схему валидации

```bash
docker cp validation.js service_template-mongodb-1:/validation.js
docker exec service_template-mongodb-1 mongosh /validation.js
```

При запуске `validation.js` выводится:
```
вставка прошла
ожидаемая ошибка (пустой логин): Document failed validation
ожидаемая ошибка (нет first_name): Document failed validation
ожидаемая ошибка (символы в логине): Document failed validation
ожидаемая ошибка (возраст > 150): Document failed validation
ожидаемая ошибка (пустой контент): Document failed validation
ожидаемая ошибка (пустой текст): Document failed validation
```

API работает и при включённой валидации. После проверки валидацию можно отключить:

```bash
docker exec -it service_template-mongodb-1 mongosh --eval "
use('social_network');
db.runCommand({collMod: 'wall_posts', validator: {}, validationLevel: 'off'});
db.runCommand({collMod: 'chat_messages', validator: {}, validationLevel: 'off'});
db.runCommand({collMod: 'users', validator: {}, validationLevel: 'off'});
"
```

---

## API endpoints

Все запросы, кроме `/register` и `/login`, требуют заголовок:
```
Authorization: Bearer <token>
```
Токен возвращается при успешном входе.

| Метод | URL | Описание |
|-------|-----|----------|
| POST | `/api/v1/auth/register` | Создание нового пользователя |
| POST | `/api/v1/auth/login` | Вход, возвращает `token` и `user_id` |
| POST | `/api/v1/auth/logout` | Выход (удаляет сессию) |
| GET  | `/api/v1/users?login=<login>` | Поиск пользователя по точному логину |
| GET  | `/api/v1/users?name=<строка>` | Поиск по подстроке в имени или фамилии |
| POST | `/api/v1/wall/{user_id}` | Добавить запись на стену пользователя |
| GET  | `/api/v1/wall/{user_id}` | Получить все записи со стены пользователя |
| POST | `/api/v1/messages` | Отправить личное сообщение |
| GET  | `/api/v1/messages?user_id=<id>` | Получить все сообщения пользователя |

---

## Примеры запросов (Git Bash)

### Регистрация

```bash
curl -s -X POST http://localhost:8080/api/v1/auth/register \
  -H "Content-Type: application/json" \
  -d '{"login":"ivan","password":"pass123","first_name":"Ivan","last_name":"Ivanov"}'
```

Ответ:
```json
{"id":14,"login":"ivan"}
```

### Вход

```bash
curl -s -X POST http://localhost:8080/api/v1/auth/login \
  -H "Content-Type: application/json" \
  -d '{"login":"ivan","password":"pass123"}'
```

Ответ:
```json
{"token":"ebfb6cdbb48e8526532670a80a89b88e","user_id":14}
```

### Поиск пользователя по логину

```bash
curl -s "http://localhost:8080/api/v1/users?login=ivan_ivanov" \
  -H "Authorization: Bearer ebfb6cdbb48e8526532670a80a89b88e"
```

Ответ:
```json
{"login":"ivan_ivanov","first_name":"Ivan","last_name":"Ivanov"}
```

### Поиск по имени (подстрока)

```bash
curl -s "http://localhost:8080/api/v1/users?name=Ivan" \
  -H "Authorization: Bearer ebfb6cdbb48e8526532670a80a89b88e"
```

Ответ:
```json
[{"login":"ivan_ivanov","first_name":"Ivan","last_name":"Ivanov"}]
```

### Добавить запись на стену

```bash
curl -s -X POST "http://localhost:8080/api/v1/wall/14" \
  -H "Authorization: Bearer ebfb6cdbb48e8526532670a80a89b88e" \
  -H "Content-Type: application/json" \
  -d '{"content":"Hello from Ivan"}'
```

Ответ:
```json
{"owner_id":14,"author_id":14,"content":"Hello from Ivan","created_at":"2026-04-22 13:32:39"}
```

### Получить стену

```bash
curl -s "http://localhost:8080/api/v1/wall/14" \
  -H "Authorization: Bearer ebfb6cdbb48e8526532670a80a89b88e"
```

Ответ:
```json
[{"owner_id":14,"author_id":14,"content":"Hello from Ivan","created_at":"2026-04-22 13:32:39"}]
```

### Регистрация второго пользователя

```bash
curl -s -X POST http://localhost:8080/api/v1/auth/register \
  -H "Content-Type: application/json" \
  -d '{"login":"maria","password":"pass456","first_name":"Maria","last_name":"Petrova"}'
```

Ответ:
```json
{"id":15,"login":"maria"}
```

### Отправить сообщение

```bash
curl -s -X POST "http://localhost:8080/api/v1/messages" \
  -H "Authorization: Bearer ebfb6cdbb48e8526532670a80a89b88e" \
  -H "Content-Type: application/json" \
  -d '{"receiver_id":15,"text":"Hey Maria!"}'
```

Ответ:
```json
{"sender_id":14,"receiver_id":15,"text":"Hey Maria!","created_at":"2026-04-22 13:34:03"}
```

### Получить сообщения

```bash
curl -s "http://localhost:8080/api/v1/messages?user_id=14" \
  -H "Authorization: Bearer ebfb6cdbb48e8526532670a80a89b88e"
```

Ответ:
```json
[{"sender_id":14,"receiver_id":15,"text":"Hey Maria!","created_at":"2026-04-22 13:34:03"}]
```

### Выход

```bash
curl -s -X POST "http://localhost:8080/api/v1/auth/logout" \
  -H "Authorization: Bearer ebfb6cdbb48e8526532670a80a89b88e"
```

Ответ:
```json
{"message":"Logged out"}
```

---

## Структура файлов

```
.
├── README.md            
├── schema_design.md     # Проектирование модели MongoDB, обоснование embedded/references
├── data.js              # Тестовые данные 
├── queries.js           # CRUD-запросы с операторами $eq, $ne, $gt, $in, $and, $or
├── validation.js        # Схемы валидации $jsonSchema + тесты
├── docker-compose.yml   # Оркестрация: MongoDB + PostgreSQL + API
├── Dockerfile           
├── schema.sql           # Схема PostgreSQL
├── data.sql             # Тестовые данные PostgreSQL
├── configs/
│   ├── static_config.yaml   
│   └── config_vars.yaml     
└── src/
    ├── main.cpp             
    ├── MongoHelper.hpp/.cpp # Singleton-обёртка над libmongoc (insert, find)
    ├── Storage.hpp/.cpp     # In-memory хранилище сессий
    ├── Auth/                # Авторизация: register, login, logout (PostgreSQL)
    ├── User/                # Поиск пользователей (MongoDB)
    ├── Wall/                # Записи на стене (MongoDB + PostgreSQL)
    └── Chat/                # Личные сообщения (MongoDB + PostgreSQL)
```
