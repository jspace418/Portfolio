# Get Started
1. Clone this repository. Make sure you are using UNIX system such as WSL, or any Linux distro. 
2. Install Apache, PHP, and MySQL:
```bash
sudo apt update
sudo apt install apache2 php libapache2-mod-php php-mysql mysql-server -y
``` 
3. Start Apache and MySQL:
```bash
sudo service apache2 start
sudo service mysql start
```
4. Then, copy code into `/var/www/html`:
```bash
sudo cp -r /path/to/project /var/www/html
```
5. Create user in MySQL:----
```bash
sudo mysql
CREATE USER 'webuser'@'localhost' IDENTIFIED BY 'password';
```
> If you used different username and password, make sure use that credentials in [db_connect.php](InventoryManagement/db_connect.php).

After creating a user, you can access MySQl by:
```bash
mysql -u webuser -p
```
where you will be prompted to enter the password. 

6. Initialize SQL database by coping and pasting [startscript.sql](InventoryManagement/startscript.sql) in MySQL.

7. In your web browser, go to http://localhost/mainmenu.php

8. When finished, close Apache and MySQL:
```bash
sudo service apache2 stop
sudo service mysql stop
```
