# BackupTool
## 1. Description
This is a backup tool using ADB backup tool, I have combined all the steps in the one process.
You can just plug in your phone and take the desired backup of app as you want.

## Prerequisites
1. g++ (By MSYS2 16.2.0, used here)
2. adb platform tools (included here)
3. Android Backup Extractor(abe.jar) 
4. java (23.0.2 used here)

## How to Install 
1. Clone the repo
```bash
git clone https://github.com/Ved033/BackupTool.git
```
2. Hope you have installed above prerequisites
   Move the adb (better for development) to C drive. Add the path to adb.exe in Env. Variables.
3. Now You need to specify path on line no 513 as your current directory holds the tool.cpp
```cpp
string path = R"(D:\<YourDir>\<example fold>\BackupTool\)";
```
4. compile your file to a.exe and run
```bash
g++ tool.cpp -o a.exe
a.exe
```
5. Make sure before running program you must do these
```
  a. Turn on the Developer Options
  b. And Toggle the USB Debugging and allow permission (you can safely turn it off after extracting backup)
  c. Authorise your connected PC.
```
6. On selecting the desired Application the program will wait for the User Perimit on Phone.
Unlock Your Phone Choose Backup My Data.
7. Optional: Turn Off the USB Debugging in your Phone For your Safety. If you Regularly uses USB for other Purposes.

## Images
You can see some of images in the images folder for your easy reference attatching here one.
<img width="639" height="564" alt="output1" src="https://github.com/user-attachments/assets/93a280c2-9b0c-4d17-90c5-d07a6a453707" />

### Limitations
Some of the application dont support the adb backup due to newer SDKs level and Google Android Privacy Policies.

#### Idea
Useful in Extracting out your mcpe Worlds from this application.

## Invite
1. Contributors are invited to convert the application in the GUI interactive way(by PyQt, Cpp or else).
2. To make it working for more vast
3. Can have a feature extract MCPE world in the .mcworld format that's easy and good to approach
4. You are free to make this more better! Thanks.
