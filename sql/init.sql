-- IP Inventory database schema

CREATE TYPE ip_status AS ENUM ('free', 'reserved', 'assigned');

CREATE TABLE IF NOT EXISTS ip_pool (
    id            SERIAL PRIMARY KEY,
    ip            VARCHAR(45) NOT NULL UNIQUE,
    ip_type       VARCHAR(4)  NOT NULL CHECK (ip_type IN ('IPv4', 'IPv6')),
    status        ip_status   NOT NULL DEFAULT 'free',
    service_id    VARCHAR(255),
    reserved_at   TIMESTAMP,
    assigned_at   TIMESTAMP,
    created_at    TIMESTAMP   NOT NULL DEFAULT NOW(),
    updated_at    TIMESTAMP   NOT NULL DEFAULT NOW()
);

CREATE INDEX IF NOT EXISTS idx_ip_pool_status      ON ip_pool(status);
CREATE INDEX IF NOT EXISTS idx_ip_pool_service_id  ON ip_pool(service_id);
CREATE INDEX IF NOT EXISTS idx_ip_pool_reserved_at ON ip_pool(reserved_at) WHERE status = 'reserved';

-- Trigger to auto-update updated_at on row modification
CREATE OR REPLACE FUNCTION update_updated_at_column()
RETURNS TRIGGER AS $$
BEGIN
    NEW.updated_at = NOW();
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

DROP TRIGGER IF EXISTS trg_ip_pool_updated_at ON ip_pool;
CREATE TRIGGER trg_ip_pool_updated_at
    BEFORE UPDATE ON ip_pool
    FOR EACH ROW
    EXECUTE FUNCTION update_updated_at_column();
