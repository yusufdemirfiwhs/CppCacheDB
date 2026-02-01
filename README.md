# CppCacheDB

This is a simple C++ project that acts as a fast database API. It uses **Crow** for the web server and **SQLite** for saving data.

The project keeps data in **RAM** (for speed) and also saves it to the **Disk** (so data is not lost when you restart the program).

## Features
* Written in C++.
* Uses **SQLite** database.
* Runs on **Docker**.
* Simple REST API (JSON).

## How to Run (Using Docker)

If you have Docker installed, you can run this project easily.

**1. Build the project:**
```bash
docker build -t cpp-cache-db .