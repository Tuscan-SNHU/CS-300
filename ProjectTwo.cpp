// ProjectTwo.cpp
// CS 300 Project Two - ABCU Advising Assistance Program
// Author: Tuscan Zahn
// Loads course data from a CSV file into a hash table (unordered_map),
// prints a sorted course list, and looks up individual courses.

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

// Each Course stores its identifying information and prerequisite course numbers.
struct Course {
    string courseNumber;
    string courseTitle;
    vector<string> prerequisites;
};

// The course number is the key used to find each Course in the hash table.
typedef unordered_map<string, Course> CourseTable;

// Remove whitespace from the beginning and end of a string.
string trim(const string& value) {
    const string whitespace = " \t\r\n";
    const size_t first = value.find_first_not_of(whitespace);

    if (first == string::npos) {
        return "";
    }

    const size_t last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1);
}

// Normalize course numbers so lookups are case-insensitive.
string toUpperCase(string value) {
    transform(value.begin(), value.end(), value.begin(),
        [](unsigned char character) {
            return static_cast<char>(toupper(character));
        });
    return value;
}

// Split one CSV record into fields. Quoted fields and escaped quotes are supported.
bool parseCsvLine(const string& line, vector<string>& fields) {
    fields.clear();
    string field;
    bool insideQuotes = false;

    for (size_t index = 0; index < line.size(); ++index) {
        const char character = line[index];

        if (character == '"') {
            if (insideQuotes && index + 1 < line.size() && line[index + 1] == '"') {
                field += '"';
                ++index;
            } else {
                insideQuotes = !insideQuotes;
            }
        } else if (character == ',' && !insideQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += character;
        }
    }

    if (insideQuotes) {
        return false;
    }

    fields.push_back(trim(field));
    return true;
}

// Load and validate the entire file before replacing the current hash table.
// This prevents a partially loaded or invalid file from corrupting existing data.
bool loadCourseData(const string& fileName, CourseTable& courses, string& errorMessage) {
    ifstream inputFile(fileName.c_str());
    if (!inputFile.is_open()) {
        errorMessage = "Could not open file '" + fileName + "'. Check the file name and location.";
        return false;
    }

    CourseTable loadedCourses;
    vector<string> errors;
    string line;
    size_t lineNumber = 0;

    while (getline(inputFile, line)) {
        ++lineNumber;

        if (trim(line).empty()) {
            continue;
        }

        vector<string> fields;
        if (!parseCsvLine(line, fields)) {
            ostringstream message;
            message << "Line " << lineNumber << ": unmatched quotation mark in CSV record.";
            errors.push_back(message.str());
            continue;
        }

        if (fields.size() < 2) {
            ostringstream message;
            message << "Line " << lineNumber << ": expected a course number and course title.";
            errors.push_back(message.str());
            continue;
        }

        Course course;
        course.courseNumber = toUpperCase(trim(fields[0]));
        course.courseTitle = trim(fields[1]);

        if (course.courseNumber.empty() || course.courseTitle.empty()) {
            ostringstream message;
            message << "Line " << lineNumber << ": course number and title cannot be empty.";
            errors.push_back(message.str());
            continue;
        }

        // Remaining non-empty CSV fields contain prerequisite course numbers.
        for (size_t fieldIndex = 2; fieldIndex < fields.size(); ++fieldIndex) {
            const string prerequisite = toUpperCase(trim(fields[fieldIndex]));
            if (!prerequisite.empty()) {
                course.prerequisites.push_back(prerequisite);
            }
        }

        if (loadedCourses.find(course.courseNumber) != loadedCourses.end()) {
            errors.push_back("Line " + to_string(lineNumber) +
                ": duplicate course number '" + course.courseNumber + "'.");
            continue;
        }

        loadedCourses.emplace(course.courseNumber, course);
    }

    if (inputFile.bad()) {
        errors.push_back("An error occurred while reading the file.");
    }

    if (loadedCourses.empty() && errors.empty()) {
        errors.push_back("The file did not contain any course records.");
    }

    // Check prerequisites after all records have been read. This permits a
    // prerequisite to appear later in the CSV file than the course requiring it.
    for (CourseTable::const_iterator courseIterator = loadedCourses.begin();
         courseIterator != loadedCourses.end(); ++courseIterator) {
        const Course& course = courseIterator->second;

        for (size_t index = 0; index < course.prerequisites.size(); ++index) {
            const string& prerequisiteNumber = course.prerequisites[index];
            if (loadedCourses.find(prerequisiteNumber) == loadedCourses.end()) {
                errors.push_back("Course '" + course.courseNumber +
                    "' references missing prerequisite '" + prerequisiteNumber + "'.");
            }
        }
    }

    if (!errors.empty()) {
        ostringstream message;
        message << "The course data could not be loaded because of the following issue(s):";
        for (size_t index = 0; index < errors.size(); ++index) {
            message << "\n- " << errors[index];
        }
        errorMessage = message.str();
        return false;
    }

    courses.swap(loadedCourses);
    errorMessage.clear();
    return true;
}

// Print all course records in ascending alphanumeric order.
void printCourseList(const CourseTable& courses) {
    if (courses.empty()) {
        cout << "No course data is loaded. Select option 1 to load a data file first.\n";
        return;
    }

    vector<const Course*> sortedCourses;
    sortedCourses.reserve(courses.size());

    for (CourseTable::const_iterator iterator = courses.begin(); iterator != courses.end(); ++iterator) {
        sortedCourses.push_back(&iterator->second);
    }

    sort(sortedCourses.begin(), sortedCourses.end(),
        [](const Course* left, const Course* right) {
            return left->courseNumber < right->courseNumber;
        });

    cout << "Here is a sample schedule:\n\n";
    for (size_t index = 0; index < sortedCourses.size(); ++index) {
        cout << sortedCourses[index]->courseNumber << ", "
             << sortedCourses[index]->courseTitle << "\n";
    }
}

// Find a course by its number and display its title and prerequisite titles.
void printCourseInformation(const CourseTable& courses, const string& requestedNumber) {
    const string courseNumber = toUpperCase(trim(requestedNumber));
    const CourseTable::const_iterator courseIterator = courses.find(courseNumber);

    if (courseIterator == courses.end()) {
        cout << "Course '" << courseNumber << "' was not found. Please check the course number.\n";
        return;
    }

    const Course& course = courseIterator->second;
    cout << course.courseNumber << ", " << course.courseTitle << "\n";
    cout << "Prerequisites: ";

    if (course.prerequisites.empty()) {
        cout << "None\n";
        return;
    }

    // Display both the prerequisite number and its title.
    for (size_t index = 0; index < course.prerequisites.size(); ++index) {
        if (index > 0) {
            cout << "; ";
        }

        const string& prerequisiteNumber = course.prerequisites[index];
        const CourseTable::const_iterator prerequisiteIterator = courses.find(prerequisiteNumber);
        cout << prerequisiteNumber;

        if (prerequisiteIterator != courses.end()) {
            cout << " - " << prerequisiteIterator->second.courseTitle;
        }
    }

    cout << "\n";
}

// Display the menu using the wording and option numbers from the sample output.
void displayMenu() {
    cout << "\n    1. Load Data Structure.\n";
    cout << "    2. Print Course List.\n";
    cout << "    3. Print Course.\n";
    cout << "    9. Exit\n\n";
}

// Accept one complete integer input; reject trailing characters and invalid text.
bool parseMenuOption(const string& input, int& option) {
    istringstream parser(input);
    int parsedOption;

    if (!(parser >> parsedOption)) {
        return false;
    }

    parser >> ws;
    if (!parser.eof()) {
        return false;
    }

    option = parsedOption;
    return true;
}

int main() {
    CourseTable courses;
    bool isRunning = true;

    cout << "Welcome to the course planner.\n";

    while (isRunning) {
        displayMenu();
        cout << "What would you like to do? ";

        string menuInput;
        if (!getline(cin, menuInput)) {
            cout << "\nThank you for using the course planner!\n";
            break;
        }

        int option = 0;
        if (trim(menuInput).empty()) {
            cout << "Please enter one of the menu options.\n";
            continue;
        }

        if (!parseMenuOption(menuInput, option)) {
            cout << trim(menuInput) << " is not a valid option.\n";
            continue;
        }

        switch (option) {
            case 1: {
                cout << "Enter the course data file name: ";
                string fileName;
                if (!getline(cin, fileName)) {
                    cout << "\nThank you for using the course planner!\n";
                    isRunning = false;
                    break;
                }

                fileName = trim(fileName);
                string errorMessage;
                if (loadCourseData(fileName, courses, errorMessage)) {
                    cout << "Successfully loaded " << courses.size() << " courses.\n";
                } else {
                    cout << errorMessage << "\n";
                }
                break;
            }

            case 2:
                printCourseList(courses);
                break;

            case 3: {
                if (courses.empty()) {
                    cout << "No course data is loaded. Select option 1 to load a data file first.\n";
                    break;
                }

                cout << "What course do you want to know about? ";
                string courseNumber;
                if (!getline(cin, courseNumber)) {
                    cout << "\nThank you for using the course planner!\n";
                    isRunning = false;
                    break;
                }

                printCourseInformation(courses, courseNumber);
                break;
            }

            case 9:
                cout << "Thank you for using the course planner!\n";
                isRunning = false;
                break;

            default:
                cout << trim(menuInput) << " is not a valid option.\n";
                break;
        }
    }

    return 0;
}
