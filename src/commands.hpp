#pragma once
#include <iostream>
#include <filesystem>
#include <string>
using namespace std;
using namespace filesystem;

void help(const std::string& topic = "");

void newProblemSet(string setName);

void listProblemSets();

void listAllProblems(string setName);


void start(string setName);

void openArchiveCode();

void editTemplate();

void deleteSet(string setName);


/*

cprog help 

cprog list //lists all the problem sets



cprog start <problem-set-name>  //initializes dir (main.cpp, test.txt, and run.ps1 script)
Now, we are in this problem set's zone.
>>quit
>>new <problem-name> //creates <problem-name>.cpp, and run.ps1 script, opens vscode, and creates the specific obsidian <problem-name>.md (with the right template) and opens it in obsidian.
>>solved //saves the files(code to archive), the md notes, and automatically pushes to github,(for commit points) closes vscode, and obsidian
>>discard //discards current files
>>save //save without marked solved
>>resume <problem-name> //even if it is solved, or just saved but unsolved

cprog list-problems <problem-set>  //lists all the problems in that set

cprog archive-dir //opens code dir in explorer

cprog  review <problem-set-name> //intelligent review system

cprog new-set <new-problem-set-name> 

cprog delete-set <problem-set-name>

cprog stats
cprog <problem-set> stats




Clean version

cprog help
cprog list
cprog stats
cprog new-set <name>
cprog delete-set <name>

cprog <set> start

>> new <problem>
>> resume <problem>
>> save
>> solved
>> discard
>> quit


cprog <set> list
cprog <set> open <problem>
cprog <set> review
cprog <set> stats















*/