//============================================================================
// Name        : ProjectTwo.cpp
// Author      : Juan Pereida
// Version     : 1.0
// Course      : CS 300 - Analysis and Design
// Description : ABCU advising assistance program. Loads the Computer Science
//               course catalog from a comma separated file into a binary
//               search tree, prints the full catalog in alphanumeric order,
//               and prints a single course with its prerequisites.
//
//               A binary search tree was recommended in Project One because
//               it keeps the courses in sorted order as a property of its
//               shape, so printing the alphanumeric list is a single O(n)
//               in-order traversal with no sorting step and no second copy
//               of the data.
//============================================================================

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

//============================================================================
// Global definitions
//============================================================================

// Menu choices, named so the switch below reads clearly.
const int MENU_LOAD = 1;
const int MENU_PRINT_LIST = 2;
const int MENU_PRINT_COURSE = 3;
const int MENU_EXIT = 9;

// The project directions ask for prerequisite numbers and titles, but the
// sample output shows numbers only. Set this to false to match the sample
// output exactly.
const bool SHOW_PREREQUISITE_TITLES = true;

/**
 * Holds the data from a single line of the input file.
 */
struct Course {
    string courseNumber;
    string courseTitle;
    vector<string> prerequisites;
};

/**
 * Internal tree node. Courses smaller than this one go left, larger go right.
 */
struct Node {
    Course course;
    Node* left;
    Node* right;

    Node() {
        left = nullptr;
        right = nullptr;
    }

    Node(Course aCourse) : Node() {
        course = aCourse;
    }
};

//============================================================================
// Binary search tree class definition
//============================================================================

class BinarySearchTree {
private:
    Node* root;

    void addNode(Node* node, Course course);
    void inOrder(Node* node);
    void deleteTree(Node* node);

public:
    BinarySearchTree();
    virtual ~BinarySearchTree();
    void Insert(Course course);
    Course Search(string courseNumber);
    void PrintCourseList();
    bool IsEmpty();
};

/**
 * Default constructor
 */
BinarySearchTree::BinarySearchTree() {
    root = nullptr;
}

/**
 * Destructor. Releases every node that was allocated with new.
 */
BinarySearchTree::~BinarySearchTree() {
    deleteTree(root);
    root = nullptr;
}

/**
 * Report whether any course has been loaded yet.
 */
bool BinarySearchTree::IsEmpty() {
    return root == nullptr;
}

/**
 * Insert a course into the tree.
 */
void BinarySearchTree::Insert(Course course) {
    if (root == nullptr) {
        root = new Node(course);
    } else {
        addNode(root, course);
    }
}

/**
 * Place a course below the given node using recursive BST insertion.
 */
void BinarySearchTree::addNode(Node* node, Course course) {
    if (course.courseNumber < node->course.courseNumber) {
        if (node->left == nullptr) {
            node->left = new Node(course);
        } else {
            addNode(node->left, course);
        }
    } else {
        if (node->right == nullptr) {
            node->right = new Node(course);
        } else {
            addNode(node->right, course);
        }
    }
}

/**
 * Find one course by its course number.
 *
 * @return the matching course, or a course with an empty number if not found
 */
Course BinarySearchTree::Search(string courseNumber) {
    Node* current = root;

    while (current != nullptr) {
        if (courseNumber == current->course.courseNumber) {
            return current->course;
        }

        if (courseNumber < current->course.courseNumber) {
            current = current->left;
        } else {
            current = current->right;
        }
    }

    // An empty course number tells the caller nothing was found.
    return Course();
}

/**
 * Print every course in alphanumeric order.
 */
void BinarySearchTree::PrintCourseList() {
    inOrder(root);
}

/**
 * In-order traversal visits left, then the node, then right, which produces
 * the course numbers in ascending order without any sorting step.
 */
void BinarySearchTree::inOrder(Node* node) {
    if (node != nullptr) {
        inOrder(node->left);
        cout << node->course.courseNumber << ", "
             << node->course.courseTitle << endl;
        inOrder(node->right);
    }
}

/**
 * Delete children before their parent so the whole tree is freed safely.
 */
void BinarySearchTree::deleteTree(Node* node) {
    if (node != nullptr) {
        deleteTree(node->left);
        deleteTree(node->right);
        delete node;
    }
}

//============================================================================
// String helpers
//============================================================================

/**
 * Remove leading and trailing whitespace, including the carriage return that
 * Windows style files leave at the end of every line.
 */
string Trim(string text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return "";
    }

    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, (last - first) + 1);
}

/**
 * Convert a string to uppercase so lookups are not case sensitive.
 */
string ToUpper(string text) {
    for (size_t i = 0; i < text.length(); ++i) {
        text[i] = toupper(static_cast<unsigned char>(text[i]));
    }
    return text;
}

/**
 * Split one line on commas and trim each field.
 */
vector<string> SplitLine(string line) {
    vector<string> tokens;
    stringstream lineStream(line);
    string token;

    while (getline(lineStream, token, ',')) {
        tokens.push_back(Trim(token));
    }

    return tokens;
}

//============================================================================
// File loading
//============================================================================

/**
 * Read the course file, validate its format, and load it into the tree.
 *
 * The file is read into a buffer first so that every course number is known
 * before any prerequisite is checked. A prerequisite may legally appear on a
 * line above the course that defines it, so validation cannot happen while
 * the file is still being read.
 *
 * @param fileName the path to the comma separated course file
 * @param courseTree the tree that will hold the loaded courses
 * @return true only if the entire file loaded without an error
 */
bool LoadCourses(string fileName, BinarySearchTree* courseTree) {
    ifstream courseFile(fileName.c_str());

    if (!courseFile.is_open()) {
        cout << "Error: Unable to open " << fileName << "." << endl;
        return false;
    }

    vector<vector<string> > allRows;
    string line;
    int lineNumber = 0;

    // First pass: read and check the format of every line.
    while (getline(courseFile, line)) {
        ++lineNumber;
        line = Trim(line);

        // Skip blank lines rather than failing on them.
        if (line.empty()) {
            continue;
        }

        vector<string> tokens = SplitLine(line);

        if (tokens.size() < 2) {
            cout << "Error: Line " << lineNumber
                 << " must contain a course number and a title." << endl;
            courseFile.close();
            return false;
        }

        if (tokens[0].empty() || tokens[1].empty()) {
            cout << "Error: Line " << lineNumber
                 << " is missing a course number or title." << endl;
            courseFile.close();
            return false;
        }

        tokens[0] = ToUpper(tokens[0]);
        allRows.push_back(tokens);
    }

    courseFile.close();

    if (allRows.empty()) {
        cout << "Error: " << fileName << " contains no course data." << endl;
        return false;
    }

    // Inserting the rows in file order would build a badly shaped tree if the
    // file happened to be sorted, so the rows are shuffled first. This does
    // not change the output, because the traversal sorts on the way out.
    random_device seed;
    mt19937 generator(seed());
    shuffle(allRows.begin(), allRows.end(), generator);

    // Second pass: build the course objects and insert them.
    for (size_t i = 0; i < allRows.size(); ++i) {
        vector<string> row = allRows[i];

        if (!courseTree->Search(row[0]).courseNumber.empty()) {
            cout << "Error: Duplicate course number " << row[0]
                 << " in " << fileName << "." << endl;
            return false;
        }

        Course newCourse;
        newCourse.courseNumber = row[0];
        newCourse.courseTitle = row[1];

        // Fields 3 and beyond are prerequisites. Trailing commas produce
        // empty fields, so those are skipped instead of treated as errors.
        for (size_t field = 2; field < row.size(); ++field) {
            if (!row[field].empty()) {
                newCourse.prerequisites.push_back(ToUpper(row[field]));
            }
        }

        courseTree->Insert(newCourse);
    }

    // Third pass: now that every course is in the tree, confirm that each
    // prerequisite actually names a course that exists in the file.
    for (size_t i = 0; i < allRows.size(); ++i) {
        vector<string> row = allRows[i];

        for (size_t field = 2; field < row.size(); ++field) {
            if (row[field].empty()) {
                continue;
            }

            string prerequisiteNumber = ToUpper(row[field]);

            if (courseTree->Search(prerequisiteNumber).courseNumber.empty()) {
                cout << "Error: Prerequisite " << prerequisiteNumber
                     << " for " << row[0]
                     << " is not a course in the file." << endl;
                return false;
            }
        }
    }

    cout << allRows.size() << " courses loaded successfully." << endl;
    return true;
}

//============================================================================
// Output
//============================================================================

/**
 * Print one course, its title, and its prerequisites.
 */
void PrintCourse(BinarySearchTree* courseTree, string courseNumber) {
    Course course = courseTree->Search(ToUpper(Trim(courseNumber)));

    if (course.courseNumber.empty()) {
        cout << "Course " << ToUpper(Trim(courseNumber))
             << " was not found." << endl;
        return;
    }

    cout << course.courseNumber << ", " << course.courseTitle << endl;

    if (course.prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
        return;
    }

    cout << "Prerequisites: ";

    for (size_t i = 0; i < course.prerequisites.size(); ++i) {
        if (i > 0) {
            cout << (SHOW_PREREQUISITE_TITLES ? "; " : ", ");
        }

        cout << course.prerequisites[i];

        // Look the prerequisite up so its title can be shown alongside it.
        if (SHOW_PREREQUISITE_TITLES) {
            Course prerequisite = courseTree->Search(course.prerequisites[i]);
            if (!prerequisite.courseNumber.empty()) {
                cout << ", " << prerequisite.courseTitle;
            }
        }
    }

    cout << endl;
}

/**
 * Display the menu options.
 */
void DisplayMenu() {
    cout << endl;
    cout << "  1. Load Data Structure." << endl;
    cout << "  2. Print Course List." << endl;
    cout << "  3. Print Course." << endl;
    cout << "  9. Exit" << endl;
    cout << endl;
    cout << "What would you like to do? ";
}

/**
 * Read a whole line and convert it to a menu choice.
 *
 * Reading the line as text keeps a non-numeric entry from putting cin into a
 * failed state and looping forever.
 *
 * @param choice set to the entered number when the input is valid
 * @return true if the line held nothing but digits
 */
bool ReadMenuChoice(int& choice) {
    string input;

    if (!getline(cin, input)) {
        // End of input, for example a piped file that ran out. Treat as exit.
        choice = MENU_EXIT;
        return true;
    }

    input = Trim(input);

    if (input.empty()) {
        return false;
    }

    for (size_t i = 0; i < input.length(); ++i) {
        if (!isdigit(static_cast<unsigned char>(input[i]))) {
            cout << input << " is not a valid option." << endl;
            return false;
        }
    }

    stringstream inputStream(input);
    inputStream >> choice;
    return true;
}

//============================================================================
// Main
//============================================================================

int main(int argc, char* argv[]) {
    // A file name may be passed on the command line; otherwise the user is
    // prompted for one when they choose option 1.
    string csvPath;
    if (argc == 2) {
        csvPath = argv[1];
    }

    BinarySearchTree* courseTree = new BinarySearchTree();
    bool dataLoaded = false;
    int choice = 0;

    cout << "Welcome to the course planner." << endl;

    while (choice != MENU_EXIT) {
        DisplayMenu();

        if (!ReadMenuChoice(choice)) {
            choice = 0;
            continue;
        }

        switch (choice) {

        case MENU_LOAD: {
            string fileName = csvPath;

            if (fileName.empty()) {
                cout << "Enter the name of the course data file: ";
                getline(cin, fileName);
                fileName = Trim(fileName);
            }

            if (fileName.empty()) {
                cout << "Error: A file name is required." << endl;
                break;
            }

            // Start from an empty tree so a failed or repeated load never
            // leaves half of an old catalog behind.
            delete courseTree;
            courseTree = new BinarySearchTree();

            dataLoaded = LoadCourses(fileName, courseTree);

            if (!dataLoaded) {
                delete courseTree;
                courseTree = new BinarySearchTree();
                cout << "The course data could not be loaded." << endl;
            }

            // Only reuse a command line path if it actually worked.
            if (!dataLoaded) {
                csvPath = "";
            }

            break;
        }

        case MENU_PRINT_LIST:
            if (!dataLoaded) {
                cout << "Error: Load the course data first with option 1."
                     << endl;
                break;
            }

            cout << "Here is a sample schedule:" << endl << endl;
            courseTree->PrintCourseList();
            break;

        case MENU_PRINT_COURSE: {
            if (!dataLoaded) {
                cout << "Error: Load the course data first with option 1."
                     << endl;
                break;
            }

            string courseNumber;
            cout << "What course do you want to know about? ";
            getline(cin, courseNumber);

            if (Trim(courseNumber).empty()) {
                cout << "Error: A course number is required." << endl;
                break;
            }

            PrintCourse(courseTree, courseNumber);
            break;
        }

        case MENU_EXIT:
            cout << "Thank you for using the course planner!" << endl;
            break;

        default:
            cout << choice << " is not a valid option." << endl;
            break;
        }
    }

    delete courseTree;
    return 0;
}
