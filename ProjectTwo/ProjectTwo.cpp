#include <fstream>
# include <filesystem>
# include <cstring>
# include <cerrno>
# include <sstream>
# include <iostream>
# include <stdexcept>
# include <string>
# include <vector>
# include <list>
# include <algorithm>
# include <cctype>
#include <iomanip>

using namespace std;

namespace csv { // Namespace for CSV parsing utilities
    class Error : public std::runtime_error
    {

    public:
        Error(const std::string& msg) :
            std::runtime_error(std::string("CSVparser : ").append(msg))
        {
        }
    };

    class Row
    {
    public:
        Row(const std::vector<std::string>&);
        ~Row(void);

    public:
        unsigned int size(void) const;
        void push(const std::string&);
        bool set(const std::string&, const std::string&);

    private:
        const std::vector<std::string> _header;
        std::vector<std::string> _values;

    public:

        template<typename T>
        const T getValue(unsigned int pos) const
        {
            if (pos < _values.size())
            {
                T res;
                std::stringstream ss;
                ss << _values[pos];
                ss >> res;
                return res;
            }
            throw Error("can't return this value (doesn't exist)");
        }
        const std::string operator[](unsigned int) const;
        const std::string operator[](const std::string& valueName) const;
        friend std::ostream& operator<<(std::ostream& os, const Row& row);
        friend std::ofstream& operator<<(std::ofstream& os, const Row& row);
    };

    enum DataType {
        eFILE = 0,
        ePURE = 1
    };

	class Parser // Class to parse CSV files and provide access to rows and columns
    {

    public:
        Parser(const std::string&, const DataType& type = eFILE, char sep = ',');
        ~Parser(void);

    public:
        Row& getRow(unsigned int row) const;
        unsigned int rowCount(void) const;
        unsigned int columnCount(void) const;
        std::vector<std::string> getHeader(void) const;
        const std::string getHeaderElement(unsigned int pos) const;
        const std::string& getFileName(void) const;

    public:
        bool deleteRow(unsigned int row);
        bool addRow(unsigned int pos, const std::vector<std::string>&);
        void sync(void) const;

    protected:
        void parseHeader(void);
        void parseContent(void);

    private:
        std::string _file;
        const DataType _type;
        const char _sep;
        std::vector<std::string> _originalFile;
        std::vector<std::string> _header;
        std::vector<Row*> _content;

    public:
        Row& operator[](unsigned int row) const;
    };

	Parser::Parser(const std::string& data, const DataType& type, char sep) // Constructor to initialize the parser with either a file or pure content
        : _type(type), _sep(sep)
    {
        std::string line;
        if (type == eFILE)
        {
            _file = data;
            std::ifstream ifile(_file.c_str());
            if (ifile.is_open())
            {
                while (ifile.good())
                {
                    getline(ifile, line);
                    if (line != "")
                        _originalFile.push_back(line);
                }
                ifile.close();

                if (_originalFile.size() == 0)
                    throw Error(std::string("No Data in ").append(_file));

                parseHeader();
                parseContent();
            }
            else
                throw Error(std::string("Failed to open ").append(_file));
        }
        else
        {
            std::istringstream stream(data);
            while (std::getline(stream, line))
                if (line != "")
                    _originalFile.push_back(line);
            if (_originalFile.size() == 0)
                throw Error(std::string("No Data in pure content"));

            parseHeader();
            parseContent();
        }
    }

	Parser::~Parser(void) // Destructor to free any allocated memory
    {
        for (auto it = _content.begin(); it != _content.end(); it++)
            delete* it;
    }

	void Parser::parseHeader(void) // Implement parsing the header of the CSV file
    {
        std::stringstream ss(_originalFile[0]);
        std::string item;

        while (std::getline(ss, item, _sep))
            _header.push_back(item);
    }

	void Parser::parseContent(void) // Implement parsing the content of the CSV file
    {
        std::vector<std::string>::iterator it;

        it = _originalFile.begin();

        for (; it != _originalFile.end(); it++)
        {
            bool quoted = false;
            int tokenStart = 0;
            unsigned int i = 0;

            Row* row = new Row(_header);

            for (; i != it->length(); i++)
            {
                if (it->at(i) == '"')
                    quoted = ((quoted) ? (false) : (true));
                else if (it->at(i) == ',' && !quoted)
                {
                    row->push(it->substr(tokenStart, i - tokenStart));
                    tokenStart = i + 1;
                }
            }

            row->push(it->substr(tokenStart, it->length() - tokenStart));

            while (row->size() < _header.size())
                row->push(std::string());

            while (_header.size() < row->size()) {
                _header.push_back(std::string("ExtraColumn") + std::to_string(_header.size()));
            }

            _content.push_back(row);
        }
    }

	Row& Parser::getRow(unsigned int rowPosition) const // Implement getting a specific row by position
    {
        if (rowPosition < _content.size())
            return *(_content[rowPosition]);
        throw Error("can't return this row (doesn't exist)");
    }

	Row& Parser::operator[](unsigned int rowPosition) const // Implement operator[] to access a specific row by position
    {
        return Parser::getRow(rowPosition);
    }

	unsigned int Parser::rowCount(void) const // Implement getting the number of rows in the CSV file
    {
        return _content.size();
    }

	unsigned int Parser::columnCount(void) const // Implement getting the number of columns in the CSV file
    {
        return _header.size();
    }

	std::vector<std::string> Parser::getHeader(void) const // Implement getting the header of the CSV file as a vector of strings
    {
        return _header;
    }

    const std::string Parser::getHeaderElement(unsigned int pos) const // Implement getting a specific header element by position
    {
        if (pos >= _header.size())
            throw Error("can't return this header (doesn't exist)");
        return _header[pos];
    }

	bool Parser::deleteRow(unsigned int pos) // Implement deleting a row from the CSV content at a specific position
    {
        if (pos < _content.size())
        {
            delete _content[pos];
            _content.erase(_content.begin() + pos);
            return true;
        }
        return false;
    }

	bool Parser::addRow(unsigned int pos, const std::vector<std::string>& r) // Implement adding a row to the CSV content at a specific position
    {
        Row* row = new Row(_header);

        for (auto it = r.begin(); it != r.end(); it++)
            row->push(*it);

        if (pos <= _content.size())
        {
            _content.insert(_content.begin() + pos, row);
            return true;
        }
        return false;
    }

	void Parser::sync(void) const // Implement syncing the content back to the file if the parser was initialized with a file
    {
        if (_type == DataType::eFILE)
        {
            std::ofstream f;
            f.open(_file, std::ios::out | std::ios::trunc);

            // header
            unsigned int i = 0;
            for (auto it = _header.begin(); it != _header.end(); it++)
            {
                f << *it;
                if (i < _header.size() - 1)
                    f << ",";
                else
                    f << std::endl;
                i++;
            }

            for (auto it = _content.begin(); it != _content.end(); it++)
                f << **it << std::endl;
            f.close();
        }
    }

	const std::string& Parser::getFileName(void) const // Implement getting the file name if the parser was initialized with a file
    {
        return _file;
    }

    /*
    ** ROW
    */

    Row::Row(const std::vector<std::string>& header)
        : _header(header) {
    }

    Row::~Row(void) {}

    unsigned int Row::size(void) const
    {
        return _values.size();
    }

    void Row::push(const std::string& value)
    {
        _values.push_back(value);
    }

    bool Row::set(const std::string& key, const std::string& value)
    {
        std::vector<std::string>::const_iterator it;
        int pos = 0;

        for (it = _header.begin(); it != _header.end(); it++)
        {
            if (key == *it)
            {
                _values[pos] = value;
                return true;
            }
            pos++;
        }
        return false;
    }

    const std::string Row::operator[](unsigned int valuePosition) const
    {
        if (valuePosition < _values.size())
            return _values[valuePosition];
        throw Error("can't return this value (doesn't exist)");
    }

    const std::string Row::operator[](const std::string& key) const
    {
        std::vector<std::string>::const_iterator it;
        int pos = 0;

        for (it = _header.begin(); it != _header.end(); it++)
        {
            if (key == *it)
                return _values[pos];
            pos++;
        }

        throw Error("can't return this value (doesn't exist)");
    }

    std::ostream& operator<<(std::ostream& os, const Row& row)
    {
        for (unsigned int i = 0; i != row._values.size(); i++)
            os << row._values[i] << " | ";

        return os;
    }

    std::ofstream& operator<<(std::ofstream& os, const Row& row)
    {
        for (unsigned int i = 0; i != row._values.size(); i++)
        {
            os << row._values[i];
            if (i < row._values.size() - 1)
                os << ",";
        }
        return os;
    }
}

//============================================================================
// Global definitions visible to all methods and classes
//============================================================================

// forward declarations
double strToDouble(string str, char ch);

// define a structure to hold course information
struct Course {
    string courseNumber; // unique identifier
    string courseName;
    vector <string> prerequisites;
};

// Internal structure for tree node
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
// Binary Search Tree class definition
//============================================================================

/**
 * Define a class containing data members and methods to
 * implement a binary search tree
 */
class BinarySearchTree {

private:
    Node* root;

    void addNode(Node* node, Course course);
    void inOrder(Node* node);
    Node* removeNode(Node* node, string bidId);

public:
    BinarySearchTree();
    virtual ~BinarySearchTree();
    void InOrder();
    void Insert(Course course);
    void Remove(string courseNumber);
    Course Search(string courseNumber);
};

/**
 * Default constructor
 */
BinarySearchTree::BinarySearchTree() {

    root = nullptr; //root is equal to nullptr
}

/**
 * Destructor
 */
BinarySearchTree::~BinarySearchTree() {
    if (root != nullptr) {
        removeNode(root, root->course.courseNumber); // recurse from root deleting every node
    }
}

/**
 * Traverse the tree in order
 */
void BinarySearchTree::InOrder() {

    inOrder(root); // call inOrder fuction and pass root

}

/**
 * Insert a bid
 */
void BinarySearchTree::Insert(Course course) {

    if (root == nullptr) { // checks if the root is null
        root = new Node(course); // if so, create a new node and set it to root
    }
    else { // otherwise, call addNode to add bid to the tree
        addNode(root, course);
    }
}

/**
 * Search for a bid
 */
Course BinarySearchTree::Search(string courseNumber) {
    // Convert search input to uppercase
    transform(courseNumber.begin(), courseNumber.end(),
        courseNumber.begin(), ::toupper);

    Node* current = root; // set current node to root to initialize search

    while (current != nullptr) { // keep looping downwards until bottom reached
        if (current->course.courseNumber == courseNumber) { // if match found, return the current course
            return current->course;
        }
        else if (current->course.courseNumber < courseNumber) { // if current course is smaller than the search criteria then traverse right
            current = current->right;
        }
        else {
            current = current->left; // else larger so traverse left
        }
    }
    Course bid; // create empty course to return if no match found
    return bid; // if no match found, return an empty course
}


/**
 * Add a course to some node (recursive)
 *
 * @param node Current node in tree
 * @param course Course to be added
 */
void BinarySearchTree::addNode(Node* node, Course course) {
    // FIXME (6b) Implement inserting a course into the tree
    Node* current = node;

    while (current != nullptr) { // keep looping downwards until bottom reached
        if (current->course.courseNumber == course.courseNumber) { // if match found, update current course and return
            current->course = course;
            return;
        }
        else if (current->course.courseNumber < course.courseNumber) { // if current course is smaller than the search criteria then traverse right
            if (current->right == nullptr) { // if right node is null, create new node and set it to right
                current->right = new Node(course);
                return;
            }
            else {
                current = current->right; // else move current to right node
            }
        }
        else { // else larger so traverse left
            if (current->left == nullptr) { // if left node is null, create new node and set it to left
                current->left = new Node(course);
                return;
            }
            else {
                current = current->left; // else move current to left node
            }
        }
    }
}

/**
 * Remove a course from some node (recursive)
 */
Node* BinarySearchTree::removeNode(Node* node, string courseNumber) {
    Node* parent = nullptr;
    Node* current = node;

    while (current != nullptr) { // keep looping downwards until bottom reached or matching course found
        if (current->course.courseNumber == courseNumber) { // if match found, remove current node
            if (current->left == nullptr && current->right == nullptr) { // if left node = nullptr && right node = nullptr delete node
                if (parent == nullptr) {
                    node = nullptr;
                }
                else if (parent->left == current) { // if left node of parent is current node
                    parent->left = nullptr; // set left node of parent to null ptr
                }
                else {
                    parent->right = nullptr;
                }
                delete current; // delete current node
            }
            else if (current->left != nullptr && current->right == nullptr) { // if left node != nullptr && right node = nullptr delete node
                if (parent == nullptr) { // if parent is null ptr
                    node = current->left; // set node to left node of current
                }
                else if (parent->left == current) { // if left node of parent is current node
                    parent->left = current->left; // set left node of parent to left node of current
                }
                else {
                    parent->right = current->left;
                }
                delete current;
            }
            else if (current->left == nullptr && current->right != nullptr) { // if left node = nullptr && right node != nullptr delete node
                if (parent == nullptr) { // if parent is null ptr
                    node = current->right; // set node to right node of current
                }
                else if (parent->left == current) { // if left node of parent is current node
                    parent->left = current->right; // set left node of parent to right node of current
                }
                else {
                    parent->right = current->right;
                }
                delete current;
            }
            else { // otherwise more than one child so find the minimum
                Node* temp = current->right; // create temp node to right
                while (temp->left != nullptr) { // while left node is not nullptr keep moving temp left
                    temp = temp->left; // move temp to left node
                }
                current->course = temp->course; // make node course (right) equal to temp course (left)
                current->right = removeNode(current->right, temp->course.courseNumber); // remove right node using recursive call
            }
            return node;
        }
        else if (current->course.courseNumber < courseNumber) { // if current course is smaller than the search criteria then traverse right
            parent = current; // set parent to current node
            current = current->right; // move current to right node
        }
        else { // else larger so traverse left
            parent = current;
            current = current->left;
        }
    }
    return node; // if no match found, return node
}

void BinarySearchTree::inOrder(Node * node) { // left, root, right order
    if (node != nullptr) {
        inOrder(node->left);

        // Print course number and name
        cout << node->course.courseNumber << ", "
            << node->course.courseName << endl;

        inOrder(node->right);
    }
}
    


//============================================================================
// Static methods used for testing
//============================================================================

/**
 * Display the course information to the console (std::out)
 *
 * @param course struct containing the course info
 */
    void displayCourse(Course course) {
        cout << course.courseNumber << ": " << course.courseName << ", " << endl;
        // Print prerequisites on the same line separated by commas
        if (!course.prerequisites.empty()) {
            cout << "Prerequisites: ";
            for (size_t i = 0; i < course.prerequisites.size(); ++i) {
                if (i) cout << ", ";
                cout << course.prerequisites[i];
            }
            cout << endl;
        }
        else {
            cout << "Prerequisites: None" << endl;
        }
    }

    // Trim whitespace from both ends
    static std::string trim(const std::string& s) {
        const std::string ws = " \t\n\r";
        size_t start = s.find_first_not_of(ws);
        if (start == std::string::npos) return std::string();
        size_t end = s.find_last_not_of(ws);
        return s.substr(start, end - start + 1);
    }

    // Split prerequisites field into multiple tokens using common delimiters
    static std::vector<std::string> splitPrereqs(const std::string& s) {
        std::vector<std::string> out;
        const std::string delims = ";|";
        size_t start = 0;
        while (start < s.size()) {
            size_t pos = s.find_first_of(delims, start);
            if (pos == std::string::npos) pos = s.size();
            std::string token = trim(s.substr(start, pos - start));
            if (!token.empty()) out.push_back(token);
            start = pos + 1;
        }
        return out;
    }

    /**
     * Load a CSV file containing courses into a container
     *
     * @param csvPath the path to the CSV file to load
     * @return a container holding all the courses read
     */
    void loadCourses(string csvPath, BinarySearchTree* bst) {
        cout << "Loading CSV file " << csvPath << endl;

        // initialize the CSV Parser using the given path
        csv::Parser parser(csvPath);

        try {
            // loop to read rows of a CSV file
            for (unsigned int i = 0; i < parser.rowCount(); i++) {

                // Create a data structure and add to the collection of courses
                Course course;
                course.courseNumber = parser[i][0];
                course.courseName = parser[i][1];

                // Convert search input to uppercase
                transform(course.courseNumber.begin(), course.courseNumber.end(),
                    course.courseNumber.begin(), ::toupper);

                // populate prerequisites by splitting the source field (if present)
                course.prerequisites.clear();
                for (unsigned int j = 2; j < parser.columnCount(); j++) {
                    try {
                        string prereq = parser[i][j];

                        // Trim whitespace first
                        prereq = trim(prereq);

                        // Now check if empty after trimming
                        if (!prereq.empty()) {
                            transform(prereq.begin(), prereq.end(),
                                prereq.begin(), ::toupper);
                            course.prerequisites.push_back(prereq);
                        }
                    }
                    catch (csv::Error&) {
                        break;
                    }
                }
				bst->Insert(course); // insert course into binary search tree
            }
            cout << "Course data loaded!" << endl;
        }
        catch (csv::Error& e) {
            std::cerr << e.what() << std::endl;
        }
    }


    /**
     * Simple C function to convert a string to a double
     * after stripping out unwanted char
     *
     * credit: http://stackoverflow.com/a/24875936
     *
     * @param ch The character to strip out
     */
    double strToDouble(string str, char ch) {
        str.erase(remove(str.begin(), str.end(), ch), str.end());
        return atof(str.c_str());
    }

    /**
    * The one and only main() method
    */
    int main(int argc, char* argv[]) {
        BinarySearchTree* bst = new BinarySearchTree();
        int choice = 0;
        string courseNumber;
        string fileName;

        cout << "Welcome to the course planner." << endl;

        while (choice != 9) {
            cout << endl;
            cout << "1. Load Data Structure." << endl;
            cout << "2. Print Course List." << endl;
            cout << "3. Print Course." << endl;
            cout << "9. Exit" << endl;
            cout << "What would you like to do? ";
            string choiceInput;
            getline(cin, choiceInput);

            // Validate input is not empty
            if (!choiceInput.empty()) {
                try {
                    choice = stoi(choiceInput);
                }
                catch (exception& e) {
                    cout << "Invalid input, please enter a number." << endl;
                    continue;
                }
            }

            switch (choice) {

            case 1:
                cout << "Enter file name: ";
                getline(cin, fileName);
                if (fileName.empty()) { // If empty try again
                    getline(cin, fileName);
                }
                loadCourses(fileName, bst);  // Use existing loadCourses function
                break;

            case 2:
                bst->InOrder();  // Use existing InOrder function
                break;

            case 3:
                cout << "What course do you want to know about? ";
                getline(cin, courseNumber);
                if (courseNumber.empty()) {
                    getline(cin, courseNumber);
                }
               
                transform(courseNumber.begin(), courseNumber.end(), // Convert input to uppercase
                    courseNumber.begin(), ::toupper);

                {
                    Course foundCourse = bst->Search(courseNumber);
                    if (foundCourse.courseNumber.empty()) {
                        cout << "Course " << courseNumber << " not found." << endl;
                    }
                    else {
                        displayCourse(foundCourse);
                    }
                }
                break;

            case 9:
                cout << "Thank you for using the course planner!" << endl;
                break;

            default:
                cout << choice << " is not a valid option." << endl;
                break;
            }
        }

        delete bst;
        return 0;
    }