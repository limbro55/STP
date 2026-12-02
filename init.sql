BEGIN;

CREATE TABLE IF NOT EXISTS games (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    title text NOT NULL CHECK (title ~ '[^[:space:]]'),
    description text NOT NULL DEFAULT '',
    archived_at timestamptz
);

CREATE TABLE IF NOT EXISTS clients (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name text NOT NULL CHECK (name ~ '[^[:space:]]'),
    phone text NOT NULL CHECK (phone ~ '[^[:space:]]')
);

CREATE TABLE IF NOT EXISTS rentals (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    game_id bigint NOT NULL REFERENCES games(id),
    client_id bigint NOT NULL REFERENCES clients(id),
    issued_at timestamptz NOT NULL DEFAULT clock_timestamp(),
    returned_at timestamptz,
    CHECK (returned_at >= issued_at)
);

CREATE UNIQUE INDEX IF NOT EXISTS rentals_one_active_per_game
    ON rentals (game_id)
    WHERE returned_at IS NULL;

COMMIT;