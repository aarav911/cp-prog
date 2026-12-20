#include "commands.hpp"

#include <iostream>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <ctime>
#include <string>
using namespace std;
using namespace filesystem;


//----------------utils-------------

string sanitizeFilename(string name)
{
    // Windows forbidden filename characters
    string invalid = "<>:\"/\\|?*";

    for (char &c : name) {
        if (invalid.find(c) != string::npos || c < 32)
            c = '_';
        else if (isspace(static_cast<unsigned char>(c)))
            c = '_';
    }

    // Remove trailing spaces and periods
    while (!name.empty() && (name.back() == '.' || name.back() == ' '))
        name.pop_back();

    // Remove leading spaces
    while (!name.empty() && name.front() == ' ')
        name.erase(name.begin());

    if (name.empty())
        return "untitled";

    return name;
}


std::string getCurrentDateTime() {

    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");

    return ss.str();
}


//------------utils end-------------------













string archiveDir = "C:\\Users\\aarav\\_Desktop\\Competitive Programming\\code";
path cpTemplate = "C:\\Users\\aarav\\_Desktop\\Competitive Programming\\template";
path p = "C:\\Users\\aarav\\_Desktop\\Competitive Programming\\code"; //This is where the code is saved.
path codeDir = "C:\\Users\\aarav\\Code\\cp"; //This is where the coding takes place.

void help(const string& topic)
{
    if (!topic.empty()) {
        if (topic == "start-set") {
            cout << "Usage:\n"
                 << "  cprog start-set <set-name>\n\n"
                 << "Opens an interactive workspace for a problem set.\n";
            return;
        }
        if (topic == "new-set") {
            cout << "Usage:\n"
                 << "  cprog new-set <set-name>\n\n"
                 << "Creates a new problem set and its solved/unsolved indexes.\n";
            return;
        }
        if (topic == "delete-set") {
            cout << "Usage:\n"
                 << "  cprog delete-set <set-name>\n\n"
                 << "Permanently deletes a problem set and every saved solution in it.\n";
            return;
        }
        if (topic == "list") {
            cout << "Usage:\n"
                 << "  cprog list\n\n"
                 << "Lists all available problem sets.\n";
            return;
        }
        if (topic == "list-problems") {
            cout << "Usage:\n"
                 << "  cprog list-problems <set-name>\n\n"
                 << "Lists the solved and unsolved problems in a set.\n";
            return;
        }
        if (topic == "archive-dir") {
            cout << "Usage:\n"
                 << "  cprog archive-dir\n\n"
                 << "Opens the root archive folder in Explorer.\n";
            return;
        }
        if (topic == "edit-template") {
            cout << "Usage:\n"
                 << "  cprog edit-template\n\n"
                 << "Opens the template folder in VS Code for editing.\n";
            return;
        }
        cout << "No detailed help for '" << topic << "'. Run 'cprog help'.\n";
        return;
    }

    cout
        << "CP PROG  - Competitive Programming Practice Workspace\n"
        << "================================================\n\n"
        << "Usage:\n"
        << "  cprog <command> [arguments]\n\n"
        << "Commands:\n"
        << "  list                     List all problem sets\n"
        << "  new-set <name>           Create a problem set\n"
        << "  delete-set <name>        Permanently delete a problem set\n"
        << "  start-set <name>         Enter a problem-set workspace\n"
        << "  list-problems <name>     Show solved and unsolved problems\n"
        << "  archive-dir              Open the archive folder\n"
        << "  edit-template            Open the template folder in VS Code\n"
        << "  help [command]           Show help (optionally for a command)\n\n"
        << "Quick start:\n"
        << "  cprog new-set contests\n"
        << "  cprog start-set contests\n\n"
        << "Inside a workspace:\n"
        << "  new <problem-name>       Start a new problem\n"
        << "  resume <problem-name>    Reopen an archived solution\n"
        << "  solved                   Archive as solved\n"
        << "  save                     Archive as unsolved\n"
        << "  discard                  Clear the active problem\n"
        << "  current                  Show the active problem\n"
        << "  help                     Show workspace commands\n"
        << "  quit / exit              Leave the workspace\n";
}



void newProblemSet(string setName){
    setName = sanitizeFilename(setName);
    create_directories(p);
    const path setPath = p/setName;
    if (exists(setPath)) {
        cout << "A problem set named '" << setName << "' already exists.\n";
        return;
    }
    create_directory(setPath);
    ofstream(setPath/"solvedProblems.txt").close();
    ofstream(setPath/"unsolvedProblems.txt").close();
    cout << "Created problem set '" << setName << "'.\n";
}

void listProblemSets()
{
    create_directories(p);
    bool found = false;
    cout << "PROBLEM SETS\n";
    cout << "------------\n";
    int i = 1;
    for (const auto& set : directory_iterator(p)) {
        if (set.is_directory()) {
            cout << "  " << i++ << ". " << set.path().filename().string() << "\n";
            found = true;
        }
    }
    if (!found) {
        cout << "  No problem sets yet.\n";
        cout << "\nGet started with: cprog new-set <name>\n";
        return;
    }
}

void listAllProblems(string setName)
{
    setName = sanitizeFilename(setName);
    const path setPath = p/setName;
    if (!exists(setPath)) {
        cerr << "Problem set '" << setName << "' does not exist.\n";
        return;
    }

    cout<<"SOLVED\n";
    cout<<"------\n";
    std::ifstream file(p/setName/"solvedProblems.txt");

    if (!file.is_open()) {
        std::cerr << "  (no solved index found)\n";
        return;
    }
    if (file.peek() == ifstream::traits_type::eof()) cout << "  (none)\n";
    else std::cout << file.rdbuf();
    file.close();
    cout<<"\nUNSOLVED\n";
    cout<<"--------\n";
    std::ifstream file2(p/setName/"unsolvedProblems.txt");

    if (!file2.is_open()) {
        std::cerr << "  (no unsolved index found)\n";
        return;
    }
    if (file2.peek() == ifstream::traits_type::eof()) cout << "  (none)\n";
    else std::cout << file2.rdbuf();
    file2.close();
}

void deleteSet(string setName)
{
    setName = sanitizeFilename(setName);
    if(exists(p/setName)){
        remove_all(p/setName);
        cout << "Deleted problem set '" << setName << "'.\n";
    } else {
        cerr << "Problem set '" << setName << "' does not exist.\n";
    }
}

void start(string setName)
{
    setName = sanitizeFilename(setName);
    if(!exists(p/setName)){
        cout<<"Problem set '" << setName << "' does not exist.\n";
        cout<<"Create it with: cprog new-set " << setName << "\n";
        return;
    }
    create_directories(codeDir);
    cout << "Workspace: " << setName << "\n";
    cout << "Type 'help' for commands, or 'quit' to leave.\n";
    string input;
    string currentProblem;
    
    while(true){
        std::cout << ">> ";
        //read input
        if(!getline(cin, input)){
            break;
        }

        //parse
        stringstream ss(input);
        string command;
        ss>>command;

        if(command.empty()) continue;

        if(command == "quit" || command == "exit"){
            if(currentProblem != ""){
                cout<<"There is an unfinished problem: " + currentProblem<<endl;
                cout<<"Discard it and exit? [y/N]: ";

                string choice;
                getline(cin, choice);
                if(choice == "y" || choice == "Y"){
                     currentProblem = ""; 
                     {
                        //remove everything from codeDir
                        for(const auto& entry: directory_iterator(codeDir)){
                            remove_all(entry.path());
                        }
                     }
                     break;
                }
                continue;
            }
            break;
        }
        else if(command == "help"){
            cout << "Workspace commands:\n"
                 << "  new <problem-name>       Start a problem\n"
                 << "  resume <problem-name>    Reopen an archived solution\n"
                 << "  solved                   Mark active problem solved\n"
                 << "  save                     Save active problem as unsolved\n"
                 << "  discard                  Clear active problem without saving\n"
                 << "  current                  Show active problem\n"
                 << "  quit / exit              Leave the workspace\n";
        }
        else if(command == "new"){
            string problemName;
            getline(ss >> ws, problemName);
            if (problemName.empty()) {
                cout << "Usage: new <problem-name>\n";
                continue;
            }
            problemName = sanitizeFilename(problemName);
            if (currentProblem != "") {
                cout << "A problem is already active: " << currentProblem << "\n";
                cout << "Save, solve, or discard it before starting another.\n";
                continue;
            }
            if (!exists(cpTemplate) || !is_directory(cpTemplate)) {
                cout << "Template folder was not found: " << cpTemplate << "\n";
                continue;
            }
            currentProblem = problemName;


            //copy all the stuff from cpTempalate, paste it in codeDir, with main.cpp file name changed to problemName.cpp
            for (const auto& entry: directory_iterator(cpTemplate)){
                string filename = entry.path().filename().string();
                if(filename == "main.cpp") filename = problemName+".cpp";
                copy(entry.path(), codeDir/filename, copy_options::recursive |
                copy_options::overwrite_existing);
            }
            
            //open code . 
            system(("code \"" + codeDir.string() + "\"").c_str());

        }
        else if(command == "current") {
            if (currentProblem.empty()) cout << "No active problem.\n";
            else cout << "Active problem: " << currentProblem << "\n";
        }
        else if(command == "solved"){
            if(currentProblem == ""){
                cout<<"Use 'new <problem-name>' to start a problem.\n";
                continue;
            }
            //copy the .cpp file to the setName dir
            for (const auto& entry : directory_iterator(codeDir)){
                if(entry.is_regular_file() && entry.path().extension() == ".cpp"){
                    copy_file(
                        entry.path(),
                        p/setName/entry.path().filename(),
                        copy_options::overwrite_existing
                    );
                }
            }
            //add filename to solvedProblems.txt
            ofstream file(p/setName/"solvedProblems.txt", std::ios::app);
            file << currentProblem + " @ " +  getCurrentDateTime() << "\n";
            cout << "Marked solved: " << currentProblem << "\n";
            //remove everything from codeDir
            for(const auto& entry: directory_iterator(codeDir)){
                remove_all(entry.path());
            }
            //set current problem to none
            currentProblem = "";

        }

        else if(command == "save"){
            if(currentProblem == ""){
                cout<<"Use 'new <problem-name>' to start a problem.\n";
                continue;
            }
            //copy the .cpp file to the setName dir
            for (const auto& entry : directory_iterator(codeDir)){
                if(entry.is_regular_file() && entry.path().extension() == ".cpp"){
                    copy_file(
                        entry.path(),
                        p/setName/entry.path().filename(),
                        copy_options::overwrite_existing
                    );
                }
            }
            //add filename to unsolvedProblems.txt
            ofstream file(p/setName/"unsolvedProblems.txt", std::ios::app);
            file << currentProblem + " @ " +  getCurrentDateTime() << "\n";
            cout << "Saved for later: " << currentProblem << "\n";
            //remove everything from codeDir
            for(const auto& entry: directory_iterator(codeDir)){
                remove_all(entry.path());
            }
            //set current problem to none
            currentProblem = "";


        }
        else if(command == "discard"){
            if (currentProblem.empty()) {
                cout << "No active problem to discard.\n";
            } else {
                cout << "Discarded: " << currentProblem << "\n";
                currentProblem = "";
                for(const auto& entry: directory_iterator(codeDir)){
                    remove_all(entry.path());
                }
            }
        }
        else if(command == "resume"){
            //get the name
            string problemName;
            getline(ss >> ws, problemName);
            if (problemName.empty()) {
                cout << "Usage: resume <problem-name>\n";
                continue;
            }
            problemName = sanitizeFilename(problemName);
            if (problemName.size() >= 4 && problemName.compare(problemName.size()-4, 4, ".cpp") == 0)
                problemName = problemName.substr(0, problemName.size()-4);
            if (currentProblem != "") {
                cout << "A problem is already active: " << currentProblem << "\n";
                continue;
            }
            //first check if that file even exists
            bool fileExists = false;
            for(const auto& entry : directory_iterator(p/setName)){
                if(entry.is_regular_file() &&
                   entry.path().filename().stem().string() == problemName &&
                   entry.path().extension() == ".cpp"){
                    fileExists = true;
                }
            }
            if(!fileExists){
                cout<<"No saved solution named '" << problemName << "' exists in this set.\n";
                continue;
            }

            currentProblem = problemName;



            //remove everything from codeDir
            for(const auto& entry: directory_iterator(codeDir)){
                remove_all(entry.path());
            }
            //put code file in codedir
            for(const auto& entry : directory_iterator(p/setName)){
                if(entry.is_regular_file() &&
                   entry.path().filename().stem().string() == problemName &&
                   entry.path().extension() == ".cpp"){
                    copy_file(entry.path(), codeDir/entry.path().filename(), copy_options::overwrite_existing);
                }
                    
                }
            
            //add other 2 files to code dir
            if (exists(cpTemplate) && is_directory(cpTemplate)) {
                for(const auto& entry : directory_iterator(cpTemplate)){
                    if(entry.path().extension() != ".cpp"){
                        copy(entry.path(), codeDir, copy_options::overwrite_existing);
                    }
                }
            }

            //open vs code
            system(("code \"" + codeDir.string() + "\"").c_str());
        }
        else {
            cout << "Unknown workspace command: " << command << "\n";
            cout << "Type 'help' for available commands.\n";
        }


    }
}

void openArchiveCode()
{
    std::string cmd = "explorer \"" + archiveDir + "\"";
    std::system(cmd.c_str());
}

void editTemplate()
{
    if (!exists(cpTemplate) || !is_directory(cpTemplate)) {
        cerr << "Template folder not found: " << cpTemplate << "\n";
        return;
    }

    string cmd = "code \"" + cpTemplate.string() + "\"";
    int result = system(cmd.c_str());
    if (result != 0) {
        cerr << "Could not open VS Code. Make sure the 'code' command is available in PATH.\n";
    }
}

