# README.md
# Sistema di Gestione delle Spese Personali e del Budget

Applicazione console in C++ con database relazionale SQLite3 per gestire categorie, spese, budget mensili e report.

- Compilatore C++ (`g++` con supporto C++17)
- Libreria di sviluppo SQLite3 (`libsqlite3-dev` su Linux, `sqlite3` su macOS)

```bash
sqlite3 spese_personali.db < sql/database.sql

g++ -std=c++17 -Wall -Wextra src/main.cpp -o spesa_app -lsqlite3

./spesa_app

```

**video demo:** https://drive.google.com/file/d/16Afv8Gi1hnWSI-NodH_aodFXpgBGFSzt/view?usp=sharing
