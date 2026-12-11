CREATE DATABASE IF NOT EXISTS fixloop CHARACTER SET utf8mb4;
USE fixloop;

CREATE USER IF NOT EXISTS 'fixloop'@'localhost' IDENTIFIED BY 'fixloop_pw';
GRANT ALL ON fixloop.* TO 'fixloop'@'localhost';

CREATE TABLE users 
(
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL,
  email VARCHAR(150) NOT NULL UNIQUE,
  role ENUM('user','provider','admin') NOT NULL DEFAULT 'user',
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE providers 
(
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(120) NOT NULL,
  type ENUM('repair','recycle','buyer') NOT NULL,
  categories VARCHAR(255) NOT NULL,          
  city VARCHAR(80),
  rating DECIMAL(2,1) DEFAULT 4.0,
  rate_multiplier DECIMAL(3,2) DEFAULT 1.00, 
  avg_days INT DEFAULT 3
);

CREATE TABLE items 
(
  id INT AUTO_INCREMENT PRIMARY KEY,
  user_id INT NOT NULL,
  title VARCHAR(150) NOT NULL,
  description TEXT,
  category VARCHAR(40) NOT NULL,
  item_condition ENUM('broken','used_good','unused') NOT NULL,
  image_data MEDIUMTEXT,
  status ENUM('submitted','offers_ready','selected','in_progress','completed','cancelled')
         NOT NULL DEFAULT 'submitted',
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
  INDEX (user_id), INDEX (status)
);

CREATE TABLE offers 
(
  id INT AUTO_INCREMENT PRIMARY KEY,
  item_id INT NOT NULL,
  provider_id INT NOT NULL,
  kind ENUM('repair','recycle','resale') NOT NULL,
  price DECIMAL(8,2) NOT NULL,   
  eta_days INT NOT NULL,
  note VARCHAR(255),
  selected TINYINT(1) DEFAULT 0,
  FOREIGN KEY (item_id) REFERENCES items(id) ON DELETE CASCADE,
  FOREIGN KEY (provider_id) REFERENCES providers(id),
  INDEX (item_id)
);

CREATE TABLE status_history 
(
  id INT AUTO_INCREMENT PRIMARY KEY,
  item_id INT NOT NULL,
  status VARCHAR(30) NOT NULL,
  changed_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY (item_id) REFERENCES items(id) ON DELETE CASCADE
);

CREATE TABLE notifications 
(
  id INT AUTO_INCREMENT PRIMARY KEY,
  user_id INT NOT NULL,
  message VARCHAR(255) NOT NULL,
  is_read TINYINT(1) DEFAULT 0,
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);

INSERT INTO users (name,email,role) VALUES
 ('Demo User','demo@fixloop.app','user'), ('Admin','admin@fixloop.app','admin');

INSERT INTO providers (name,type,categories,city,rating,rate_multiplier,avg_days) VALUES
 ('Nile Tech Repair','repair','electronics,appliances','Cairo',4.6,1.00,3),
 ('QuickFix Workshop','repair','electronics,appliances,furniture','Giza',4.2,0.85,5),
 ('Woodwright Studio','repair','furniture','Cairo',4.8,1.15,7),
 ('Stitch & Mend','repair','clothing','Cairo',4.5,1.00,2),
 ('GreenCycle Center','recycle','electronics,appliances,furniture,clothing,other','Cairo',4.4,1.00,1),
 ('E-Waste Egypt','recycle','electronics,appliances','Giza',4.3,1.00,2),
 ('Second Life Market','buyer','electronics,appliances,furniture,clothing,other','Cairo',4.1,1.00,2),
 ('Souq Reuse','buyer','electronics,furniture,clothing','Alexandria',4.0,0.90,4);
