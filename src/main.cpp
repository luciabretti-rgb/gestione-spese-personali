#include <sqlite3.h>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

namespace {

void pulisciInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

bool eseguiSQL(sqlite3* db, const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "Errore SQL: " << (errMsg ? errMsg : "sconosciuto") << "\n";
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool inizializzaSchema(sqlite3* db) {
    const std::string sql = R"SQL(
        PRAGMA foreign_keys = ON;

        CREATE TABLE IF NOT EXISTS categorie (
            id_categoria INTEGER PRIMARY KEY AUTOINCREMENT,
            nome TEXT NOT NULL UNIQUE CHECK (length(trim(nome)) > 0)
        );

        CREATE TABLE IF NOT EXISTS spese (
            id_spesa INTEGER PRIMARY KEY AUTOINCREMENT,
            data TEXT NOT NULL CHECK (
                length(data) = 10
                AND substr(data, 5, 1) = '-'
                AND substr(data, 8, 1) = '-'
                AND substr(data, 1, 4) GLOB '[0-9][0-9][0-9][0-9]'
                AND substr(data, 6, 2) IN ('01','02','03','04','05','06','07','08','09','10','11','12')
                AND substr(data, 9, 2) GLOB '[0-3][0-9]'
            ),
            importo REAL NOT NULL CHECK (importo > 0),
            descrizione TEXT,
            id_categoria INTEGER NOT NULL,
            FOREIGN KEY (id_categoria) REFERENCES categorie(id_categoria)
                ON UPDATE CASCADE
                ON DELETE RESTRICT
        );

        CREATE TABLE IF NOT EXISTS budget (
            id_budget INTEGER PRIMARY KEY AUTOINCREMENT,
            mese TEXT NOT NULL CHECK (
                length(mese) = 7
                AND substr(mese, 5, 1) = '-'
                AND substr(mese, 1, 4) GLOB '[0-9][0-9][0-9][0-9]'
                AND substr(mese, 6, 2) IN ('01','02','03','04','05','06','07','08','09','10','11','12')
            ),
            importo_limite REAL NOT NULL CHECK (importo_limite > 0),
            id_categoria INTEGER NOT NULL,
            UNIQUE (mese, id_categoria),
            FOREIGN KEY (id_categoria) REFERENCES categorie(id_categoria)
                ON UPDATE CASCADE
                ON DELETE CASCADE
        );
    )SQL";
    return eseguiSQL(db, sql);
}

void aggiungiCategoria(sqlite3* db) {
    std::string nome;
    std::cout << "Nome categoria: ";
    std::getline(std::cin, nome);

    const char* sql = "INSERT INTO categorie (nome) VALUES (?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione query.\n";
        return;
    }
    sqlite3_bind_text(stmt, 1, nome.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_DONE) {
        std::cout << "Categoria aggiunta.\n";
    } else {
        std::cerr << "Impossibile aggiungere la categoria (forse gia' esistente o vuota).\n";
    }
    sqlite3_finalize(stmt);
}

void mostraCategorie(sqlite3* db) {
    const char* sql = "SELECT id_categoria, nome FROM categorie ORDER BY nome;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore lettura categorie.\n";
        return;
    }

    std::cout << "\n--- Categorie ---\n";
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char* nome = sqlite3_column_text(stmt, 1);
        std::cout << id << ") " << (nome ? reinterpret_cast<const char*>(nome) : "") << "\n";
    }
    sqlite3_finalize(stmt);
}

void aggiungiSpesa(sqlite3* db) {
    mostraCategorie(db);

    std::string data, descrizione;
    double importo = 0.0;
    int idCategoria = 0;

    std::cout << "Data (YYYY-MM-DD): ";
    std::getline(std::cin, data);

    std::cout << "Importo: ";
    if (!(std::cin >> importo)) {
        pulisciInput();
        std::cerr << "Importo non valido.\n";
        return;
    }

    std::cout << "ID categoria: ";
    if (!(std::cin >> idCategoria)) {
        pulisciInput();
        std::cerr << "ID categoria non valido.\n";
        return;
    }
    pulisciInput();

    std::cout << "Descrizione: ";
    std::getline(std::cin, descrizione);

    const char* sql =
        "INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione query.\n";
        return;
    }

    sqlite3_bind_text(stmt, 1, data.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 2, importo);
    sqlite3_bind_text(stmt, 3, descrizione.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, idCategoria);

    if (sqlite3_step(stmt) == SQLITE_DONE) {
        std::cout << "Spesa registrata.\n";
    } else {
        std::cerr << "Errore inserimento spesa (controlla data, importo > 0 e categoria).\n";
    }
    sqlite3_finalize(stmt);
}

void impostaBudget(sqlite3* db) {
    mostraCategorie(db);

    std::string mese;
    double limite = 0.0;
    int idCategoria = 0;

    std::cout << "Mese (YYYY-MM): ";
    std::getline(std::cin, mese);

    std::cout << "Limite budget: ";
    if (!(std::cin >> limite)) {
        pulisciInput();
        std::cerr << "Limite non valido.\n";
        return;
    }

    std::cout << "ID categoria: ";
    if (!(std::cin >> idCategoria)) {
        pulisciInput();
        std::cerr << "ID categoria non valido.\n";
        return;
    }
    pulisciInput();

    const char* sql = R"SQL(
        INSERT INTO budget (mese, importo_limite, id_categoria)
        VALUES (?, ?, ?)
        ON CONFLICT(mese, id_categoria) DO UPDATE SET importo_limite = excluded.importo_limite;
    )SQL";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione query.\n";
        return;
    }

    sqlite3_bind_text(stmt, 1, mese.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 2, limite);
    sqlite3_bind_int(stmt, 3, idCategoria);

    if (sqlite3_step(stmt) == SQLITE_DONE) {
        std::cout << "Budget salvato.\n";
    } else {
        std::cerr << "Errore salvataggio budget.\n";
    }
    sqlite3_finalize(stmt);
}

void reportSpesePerCategoria(sqlite3* db) {
    const char* sql = R"SQL(
        SELECT c.nome, COALESCE(SUM(s.importo), 0.0)
        FROM categorie c
        LEFT JOIN spese s ON s.id_categoria = c.id_categoria
        GROUP BY c.id_categoria, c.nome
        ORDER BY c.nome;
    )SQL";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore report categorie.\n";
        return;
    }

    std::cout << "\n--- Totale Spese per Categoria ---\n";
    std::cout << std::fixed << std::setprecision(2);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const unsigned char* nome = sqlite3_column_text(stmt, 0);
        double totale = sqlite3_column_double(stmt, 1);
        std::cout << (nome ? reinterpret_cast<const char*>(nome) : "")
                  << ": EUR " << totale << "\n";
    }
    sqlite3_finalize(stmt);
}

void reportBudgetVsSpese(sqlite3* db) {
    std::string mese;
    std::cout << "Mese da verificare (YYYY-MM): ";
    std::getline(std::cin, mese);

    const char* sql = R"SQL(
        SELECT
            c.nome,
            b.importo_limite,
            COALESCE(SUM(s.importo), 0.0) AS speso,
            b.importo_limite - COALESCE(SUM(s.importo), 0.0) AS residuo
        FROM budget b
        JOIN categorie c ON c.id_categoria = b.id_categoria
        LEFT JOIN spese s
            ON s.id_categoria = b.id_categoria
            AND substr(s.data, 1, 7) = b.mese
        WHERE b.mese = ?
        GROUP BY b.id_budget, c.nome, b.importo_limite
        ORDER BY c.nome;
    )SQL";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore report budget.\n";
        return;
    }
    sqlite3_bind_text(stmt, 1, mese.c_str(), -1, SQLITE_TRANSIENT);

    std::cout << "\n--- Budget vs Spese (" << mese << ") ---\n";
    std::cout << std::fixed << std::setprecision(2);
    bool trovati = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        trovati = true;
        const unsigned char* nome = sqlite3_column_text(stmt, 0);
        double limite = sqlite3_column_double(stmt, 1);
        double speso = sqlite3_column_double(stmt, 2);
        double residuo = sqlite3_column_double(stmt, 3);
        std::cout << (nome ? reinterpret_cast<const char*>(nome) : "")
                  << " | Limite: " << limite
                  << " | Speso: " << speso
                  << " | Residuo: " << residuo << "\n";
    }
    if (!trovati) {
        std::cout << "Nessun budget impostato per il mese indicato.\n";
    }
    sqlite3_finalize(stmt);
}

} // namespace

int main() {
    sqlite3* db = nullptr;
    if (sqlite3_open("spese_personali.db", &db) != SQLITE_OK) {
        std::cerr << "Impossibile aprire il database SQLite3.\n";
        return 1;
    }

    if (!inizializzaSchema(db)) {
        sqlite3_close(db);
        return 1;
    }

    while (true) {
        std::cout << "\n=== Gestione Spese Personali ===\n"
                  << "1. Aggiungi categoria\n"
                  << "2. Mostra categorie\n"
                  << "3. Aggiungi spesa\n"
                  << "4. Imposta budget mensile\n"
                  << "5. Report totale per categoria\n"
                  << "6. Report budget vs spese\n"
                  << "0. Esci\n"
                  << "Scelta: ";

        int scelta = -1;
        if (!(std::cin >> scelta)) {
            pulisciInput();
            std::cout << "Scelta non valida.\n";
            continue;
        }
        pulisciInput();

        switch (scelta) {
            case 1: aggiungiCategoria(db); break;
            case 2: mostraCategorie(db); break;
            case 3: aggiungiSpesa(db); break;
            case 4: impostaBudget(db); break;
            case 5: reportSpesePerCategoria(db); break;
            case 6: reportBudgetVsSpese(db); break;
            case 0:
                sqlite3_close(db);
                std::cout << "Uscita.\n";
                return 0;
            default:
                std::cout << "Opzione non riconosciuta.\n";
                break;
        }
    }
}
