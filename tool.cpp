#include <iostream>
#include <windows.h>
#include <vector>
#include <sstream>
#include <string>
// #include <cstring>
// #include <stdio.h>
#include <chrono>
#include <ctime>
#include <algorithm>

using namespace std;

// #define GET_VAR_NAME(Variable) #Variable

static string removeNewLine(string text){
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
        text.pop_back();
    }
    return text;
};

static string trimAppPackName(string appPackName){
    int cache = 0;
    for(int i = 0; i<appPackName.length(); i++){
        if(appPackName[i] == '.'){
            cache = i;
        }
    }
    appPackName = appPackName.substr(cache+1, appPackName.length());
    // cout<<appPackName<<endl; // Debugging Output

    return appPackName;
}
static string getCurrentDateTime(){
    auto now = std::chrono::system_clock::now();
    
    time_t currentTime = chrono::system_clock::to_time_t(now);
    // cout<<"currentTime"<<currentTime<<endl; // Debugging Output
    
    string dateTime = ctime(&currentTime);
    dateTime = removeNewLine(dateTime);
    replace(dateTime.begin(), dateTime.end(), ' ', '_');
    replace(dateTime.begin(), dateTime.end(), ':', '-');

    cout << "Current Date and Time: " <<dateTime<<endl;

    return dateTime;
};

static void cleanUpHandle(string HandleName, HANDLE &cuHandle)
{ // HANDLE& reference

    // cout<<HandleName<<": "; // Debugging Output

    if (cuHandle != NULL)
    {
        if (CloseHandle(cuHandle))
        {
            // cout<<"Handle Closed"<<endl; // Debugging Output
            cuHandle = nullptr;
        }
        else
        {
            DWORD errorCloseHandle = GetLastError();
            cout << "Handle couldn't closed, Error: " << errorCloseHandle << endl;
        }
    }
    else
    {
        cout << "Handle is already closed" << endl;
    }
};

struct devInfo
{
    string AndroidVersion;
    string AndroidSDK;
    string Manufacturer;
    string Model;
};

struct ADBDevice
{
    string serial;
    string state;
    string name;
    devInfo information;
};

enum class ConnectionStatus
{
    NoDevice,
    Ready,
    Unauthorized,
    Offline,
    MultipleDevices,
    Unknown
};

struct ADBResult
{
    string output;
    DWORD exitCode = 0;
    DWORD windowsError = ERROR_SUCCESS;
    bool success = false;
};

static ADBResult runADB(const char *command)
{

    ADBResult result{};

    // METHOD 3 Modern C++ Use
    // You need to use `cmd_buff.data()` in `CreateProcessA`
    string cmd_buff = command;

    // CREATING PIPE
    SECURITY_ATTRIBUTES sa{};

    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hPipeRead = nullptr;
    HANDLE hPipeWrite = nullptr;

    WINBOOL createPipeWinBool = CreatePipe(
        &hPipeRead,
        &hPipeWrite,
        &sa,
        0);

    if (createPipeWinBool == FALSE)
    {
        cout << "CreatePipe failed" << endl;
        result.windowsError = GetLastError();
        return result;
    }

    // CREATING PROCESSES
    STARTUPINFOA si{};
    PROCESS_INFORMATION pi{};

    si.cb = sizeof(si);
    si.dwFlags |= STARTF_USESTDHANDLES;
    si.hStdOutput = hPipeWrite;
    si.hStdError = hPipeWrite;

    BOOL success = CreateProcessA(
        nullptr,
        cmd_buff.data(),
        nullptr,
        nullptr,
        TRUE,
        0,
        nullptr,
        nullptr,
        &si,
        &pi);

    if (!success)
    {
        DWORD error = GetLastError();
        result.windowsError = error;
        cout << "CreateProcessA Failed: " << error << endl;

        cleanUpHandle("hPipeRead", hPipeRead);
        cleanUpHandle("hPipeWrite", hPipeWrite);
        return result;
    }

    // CLOSE HPIPEWRITE
    cleanUpHandle("hPipeWrite", hPipeWrite);

    // READING FILE
    char out_buff[4096];
    DWORD bytesRead;

    while (ReadFile(
        hPipeRead,
        out_buff,
        sizeof(out_buff) - 1,
        &bytesRead,
        nullptr))
    {

        out_buff[bytesRead] = '\0';

        result.output.append(out_buff, bytesRead);

        // DEPRECATED USE GO TO FILE 17 FOR REFERENCE
    }

    // ERROR DUE TO READFILE
    DWORD readFileError = GetLastError();

    if (readFileError != ERROR_BROKEN_PIPE)
    {
        result.windowsError = readFileError;
        cout << "ReadFile failed. Error: " << endl;

        // EXIT DEPRECATED REFER FILE 17
    }

    auto start = std::chrono::steady_clock::now();

    DWORD WaitRes = WaitForSingleObject(pi.hProcess, INFINITE);

    auto end = std::chrono::steady_clock::now();

    auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // cout << "Wait result: " << WaitRes << '\n'; // Debugging Output
    // cout << "Wait duration: " << elapsed.count() << " ms\n"; // Debugging Output

    // WAITING UNTIL PROCESS TERMINATES
    if (WaitRes != WAIT_OBJECT_0)
    {
        result.windowsError = GetLastError();

        cleanUpHandle("hPipeRead", hPipeRead);
        cleanUpHandle("pi.hProcess", pi.hProcess);
        cleanUpHandle("pi.hThread", pi.hThread);

        cout << endl;
        return result;
    }

    // GET EXIT CODE
    DWORD exitCode;

    WINBOOL getExCoProcWinBool = GetExitCodeProcess(
        pi.hProcess,
        &result.exitCode);

    if (!getExCoProcWinBool)
    {
        DWORD error = GetLastError();
        result.windowsError = error;
        cout << "GetExitCodeProcess failed: " << endl;
    }

    // DETERMINE SUCCESS
    result.success =
        (result.windowsError == ERROR_SUCCESS &&
         result.exitCode == 0);

    cleanUpHandle("hPipeRead", hPipeRead);
    cleanUpHandle("pi.hProcess", pi.hProcess);
    cleanUpHandle("pi.hThread", pi.hThread);

    return result;
};

static string handleRunAdbError(const ADBResult &result)
{
    if (!result.success)
    {
        cout << "WIN_ERR: " << result.windowsError << std::endl;
        exit(1);
        return "false";
    }
    else if (result.exitCode == 1){
        cout << "WIN_ERR: " << result.windowsError << std::endl;
        exit(1);
        return "false";
    }
    return result.output;
}
string parseDevName(const string &SERIAL_NUM)
{
    cout << "Parsing Dev Name..." << endl;

    string cmd = "adb -s " + SERIAL_NUM + " shell getprop ro.product.model";

    auto result = runADB(cmd.c_str());
    return result.output;
};

vector<ADBDevice> parseADBDevices(const string &output)
{
    vector<ADBDevice> devices;

    istringstream stream(output);

    string line;
    string serial, state;
    string name;

    while (getline(stream, line))
    {
        istringstream iss(line);

        if (!(iss >> serial >> state))
        {
            continue;
        }
        if (line.empty() || serial == "List")
        {
            continue;
        }
        if (state == "device" ||
            state == "offline" ||
            state == "unauthorized")
        {
            ADBDevice dev;
            dev.serial = serial;
            dev.state = state;
            dev.name = parseDevName(serial);

            // cout<<dev.name + state<<endl; // Debugging outputS

            devices.push_back(dev);
        }
    }
    return devices;
};

static ConnectionStatus checkConnection(const std::vector<ADBDevice> &devices)
{

    size_t devCount = devices.size();

    if (devCount == 0)
    {
        return ConnectionStatus::NoDevice;
    }
    else if (devCount > 1)
    {
        return ConnectionStatus::MultipleDevices;
    }
    else
    { // devCount == 1
        const std::string &offered_state = devices[0].state;

        if (offered_state == "device")
        {
            return ConnectionStatus::Ready;
        }
        else if (offered_state == "unauthorized")
        {
            return ConnectionStatus::Unauthorized;
        }
        else if (offered_state == "offline")
        {
            return ConnectionStatus::Offline;
        }
    }

    return ConnectionStatus::Unknown;
};

void displayDevices(const vector<ADBDevice> &devices)
{

    cout << "\nAvailable Devices" << endl;

    for (size_t i = 0; i < devices.size(); i++)
    {
        cout << "\n[" << i + 1 << "] "
             << devices[i].name;
        cout << "    Serial: " << devices[i].serial << endl;
        cout << "    State : " << devices[i].state << endl;
    }
};

string selectedSerial(const vector<ADBDevice> &devices)
{
    cout << "============Select a device to connect==========" << endl;

    if (devices.size() != 0)
    {
        displayDevices(devices);
        cout << "Choose the index num 1,2,3..." << endl;

        unsigned int chosenDev;
        cin >> chosenDev;

        return devices[chosenDev - 1].serial;
    }
    else
    {
        cout << "No Device attatched" << endl;
        exit(0);
    }

    return "null";
};

vector<ADBDevice> deviceInformation(const string &serial, vector<ADBDevice> devices)
{
    string andVerCmd = "adb -s " + serial + " shell getprop ro.build.version.release";
    string manfacCmd = "adb -s " + serial + " shell getprop ro.product.manufacturer";
    string modelCmd = "adb -s " + serial + " shell getprop ro.product.model";
    string sdkCmd = "adb -s " + serial + " shell getprop ro.build.version.sdk";

    auto andVer = handleRunAdbError(  runADB(andVerCmd.c_str())  );
    auto manfac = handleRunAdbError(  runADB(manfacCmd.c_str())  );
    auto model = handleRunAdbError(  runADB(modelCmd.c_str())  );
    auto sdk = handleRunAdbError(  runADB(sdkCmd.c_str())  );

    devInfo deviceInfor;
    ADBDevice myadbDev;

    deviceInfor.AndroidVersion = andVer;
    deviceInfor.Manufacturer = manfac;
    deviceInfor.Model = model;
    deviceInfor.AndroidSDK = sdk;

    for (size_t i = 0; i < devices.size(); i++)
    {
        if (devices[i].serial == serial)
        {
            devices[i].information = deviceInfor;
            myadbDev = devices[i];
            break;
        }
    }

    cout << "Selected Device" << endl;
    cout << "----------------------------" << endl;
    cout << "Manufacturer:      " + myadbDev.information.Manufacturer;
    cout << "Model:             " + myadbDev.information.Model;
    cout << "Android:           " + myadbDev.information.AndroidVersion;
    cout << "AndroidSDK:        " + myadbDev.information.AndroidSDK;
    cout << "Serial:            " + myadbDev.serial << endl;
    cout << "Status:            " + myadbDev.state << endl;

    return devices;
};

struct appInfo
{
    string packageName;
    string appName;

    int minSdkVersion;
    int targetSdkVersion;

    bool allowBackup;
    bool debuggable;
};

vector<appInfo> getAppList(const string &serial, unsigned int part)
{
    string getListCmd;

    if (part == 3)
    {
        getListCmd = "adb -s " + serial + " shell pm list packages -3";
    }
    else
    {
        getListCmd = "adb -s " + serial + " shell pm list packages";
    }
    vector<appInfo> newAppInfoList;

    auto output = handleRunAdbError(  runADB(getListCmd.c_str())  );

    // cout<<output<<endl;

    istringstream stream(output);

    string line;
    appInfo newApp;

    while (getline(stream, line))
    {
        istringstream iss(line);
        newApp.packageName = line;
        newAppInfoList.push_back(newApp);
    };

    return newAppInfoList;
};

string selectApp(vector<appInfo> &appInfoList)
{
    size_t appListLength = appInfoList.size();

    for (size_t i = 0; i < appListLength; i++)
    {
        cout <<"[ " << i << " ]"<< appInfoList[i].packageName << endl;
    };

    int index;
    cin >> index;

    string appPackName = appInfoList[index].packageName;
    return appPackName;
};

void extractBackup(string &fileName, string &path){
    string extractCmd = "java -jar abe.jar unpack \"" + path + fileName + ".ab" + "\" \"" + path + fileName + ".tar" + "\"";
    
    auto backUpProc = runADB(extractCmd.c_str());
    cout<<extractCmd<<endl;

    cout << "Exit Code: " << backUpProc.exitCode << endl; // Debugging Output
    cout << "Windows Error: " << backUpProc.windowsError << endl; // Debugging Output
    cout << "ADB Output: " << backUpProc.output << endl; // Debugging Output
    cout << "Process Success: " << backUpProc.success << endl; // Debugging Output
};

void getAppBackup(string &appPackageName, const string &serial) {
    appPackageName = removeNewLine(appPackageName);
    string PackName = trimAppPackName(appPackageName);

    appPackageName.erase(0, 8);

    string fileName = PackName + "_" + getCurrentDateTime();
    string path = R"(D:\<YourDir>\<example fold>\BackupTool\)";

    // cout<<"fileName: "<<fileName<<endl; // Debugging Output
    string backUpCmd =
        "adb -s " + serial +
        " backup -apk -f \"" + path + fileName + ".ab" + "\" " +
        appPackageName;

    
    // cout<<"bkupCmd: "<<backUpCmd<<endl; // Debugging Output

    auto backUpProc = runADB(backUpCmd.c_str());

    cout << "Exit Code: " << backUpProc.exitCode << endl; // Debugging Output
    cout << "Windows Error: " << backUpProc.windowsError << endl; // Debugging Output
    cout << "ADB Output: " << backUpProc.output << endl; // Debugging Output
    cout << "Process Success: " << backUpProc.success << endl; // Debugging Output

    if (backUpProc.success) {
        cout << "Successfully backed UP\n";

        extractBackup(fileName, path);
    }
    else {
        cout << "Backup failed or was cancelled by the user.\n";
    }
};

int main()
{
    ADBResult result = runADB("adb devices");
    
    handleRunAdbError(result);

    vector<ADBDevice> devices = parseADBDevices(result.output);

    ConnectionStatus status = checkConnection(devices);

    // displayDevices(devices);
    string userChosenSerial = selectedSerial(devices);
    devices = deviceInformation(userChosenSerial, devices);

    vector<appInfo> mydeviceAppList = getAppList(userChosenSerial, 3);
    // size_t appListLength = mydeviceAppList.size();
    string packageName = selectApp(mydeviceAppList);
    getAppBackup(packageName, userChosenSerial);

    getCurrentDateTime();
    
    return 0;
}