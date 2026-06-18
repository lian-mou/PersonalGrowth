CREATE DATABASE IF NOT EXISTS personal_growth
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_0900_ai_ci;

USE personal_growth;

CREATE TABLE IF NOT EXISTS users (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    public_id CHAR(36) NOT NULL,
    username VARCHAR(20) NOT NULL,
    email VARCHAR(254) NULL,
    display_name VARCHAR(24) NOT NULL,
    password_salt VARBINARY(24) NOT NULL,
    password_hash CHAR(64) NOT NULL,
    status ENUM('active', 'locked', 'deleted') NOT NULL DEFAULT 'active',
    last_login_at DATETIME NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP
        ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uk_users_public_id (public_id),
    UNIQUE KEY uk_users_username (username),
    UNIQUE KEY uk_users_email (email),
    KEY idx_users_status (status)
) ENGINE=InnoDB
  DEFAULT CHARSET=utf8mb4
  COLLATE=utf8mb4_0900_ai_ci;
