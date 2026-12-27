# Portfolio
## Profile
Seongmin Park, Western University (Expected Graduation: June 2027)

B. Sc. Major in Data Science, Minor in Computer Science

## [Household Expenditure Report](/HouseholdExpenditure)
- Analysis using Python
- Group Project for Data Science (Machine Learning) course
- Examines how Canadian households allocate their disposable income toward shelter-related expenditures at the dissemination area level

### Disclaimer
The data used in this project have been provided by [Environics Analytics (EA)](https://environicsanalytics.com/about) with an exclusive license to use this data for the course.

The dataset is confidential and protected under a Non-Disclosure Agreement (NDA) signed between EA and Western University.

Please note that THIS DATA CANNOT BE SHARED AND WAS DELETED after this project has finished.

## [Item Inventory Management](/InventoryManagement/Inventory.md)
- Created using HTML, CSS, PHP, SQL
- Assignment for Computer Science (Database) course
- Connecting SQL database into website using php

### Demo Video
Click below to See the video

[![Demo Preview](https://img.youtube.com/vi/In62zRKPesg/maxresdefault.jpg)](https://youtu.be/In62zRKPesg)

### Instruction
1. Clone [this](/InventoryManagement). Make sure you are using UNIX such as WSL, or any Linux distro. 
2. Install Apache, PHP, and MySQL
```bash
sudo apt update
sudo apt install apache2 php libapache2-mod-php php-mysql mysql-server -y
``` 
3. Start Apache and MySQL
```bash
sudo service apache2 start
sudo service mysql start
```
4. Then, copy code into `/var/www/html`
```bash
sudo cp -r /path/to/project /var/www/html
```
5. Create user in MySQL
```bash
sudo mysql
CREATE USER 'webuser'@'localhost' IDENTIFIED BY 'password';
```
> If you used different username and password, make sure use that credentials in [db_connect.php](InventoryManagement/db_connect.php).

After creating a user, you can access MySQl by
```bash
mysql -u webuser -p
```
where you will be prompted to enter the password. 

6. Initialize SQL database by coping and pasting [startscript.sql](InventoryManagement/startscript.sql) in MySQL.

7. In your web browser, go to http://localhost/mainmenu.php

8. When finished, close Apache and MySQL
```bash
sudo service apache2 stop
sudo service mysql stop
```
## [Single Player Rhythm Game](/SinglePlayerRhythmGame/Final_Submission)
- Created using C++ and Qt.
- Course Project for Computer Science (Object-oriented Design & Analysis) course.
- Emphasis on object-oriented design, and human-computer interaction.
- Separated into 3 parts.

### Disclaimer
Per artists' request and guideline for non-profit uses, the original song files won't be published or shared to public.

See each artists' website (links can be found [here](/SinglePlayerRhythmGame/Final_Submission#acknowledgement)) for detailed guidelines.

### Part 1 - Proposal
- Focuses on design proposal, and project planning
- Details in the proposal PDF.

### Part 2 - Mid-Fidelity
- Partial implementation based on the proposal
- See [README](/SinglePlayerRhythmGame/MidFidelity/README.md) for details.

### Part 3 - Final Submission
- Complete implementation and working software.
- See [README](/SinglePlayerRhythmGame/Final_Submission/README.md) for details.
