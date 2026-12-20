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

INSERT OR IGNORE INTO categorie (nome) VALUES
   ('Alimentari'),
   ('Trasporti'),
   ('Utenze'),
   ('Svago');

INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES
   ('2025-01-10', 120.50, 'Spesa supermercato', (SELECT id_categoria FROM categorie WHERE nome = 'Alimentari')),
   ('2025-01-15',  25.00, 'Pranzo',             (SELECT id_categoria FROM categorie WHERE nome = 'Alimentari')),
   ('2025-01-22', 175.00, 'Dispensa',           (SELECT id_categoria FROM categorie WHERE nome = 'Alimentari')),
   ('2025-01-12',  45.00, 'Abbonamento',        (SELECT id_categoria FROM categorie WHERE nome = 'Trasporti')),
   ('2025-01-20',  75.00, 'Benzina',            (SELECT id_categoria FROM categorie WHERE nome = 'Trasporti')),
   ('2025-01-28',  92.40, 'Bolletta luce',      (SELECT id_categoria FROM categorie WHERE nome = 'Utenze')),
   ('2025-02-04',  38.00, 'Cinema',             (SELECT id_categoria FROM categorie WHERE nome = 'Svago'));

INSERT INTO budget (mese, importo_limite, id_categoria) VALUES
   ('2025-01', 300.00, (SELECT id_categoria FROM categorie WHERE nome = 'Alimentari')),
   ('2025-01', 150.00, (SELECT id_categoria FROM categorie WHERE nome = 'Trasporti')),
   ('2025-01', 100.00, (SELECT id_categoria FROM categorie WHERE nome = 'Utenze')),
   ('2025-02', 120.00, (SELECT id_categoria FROM categorie WHERE nome = 'Svago'));
