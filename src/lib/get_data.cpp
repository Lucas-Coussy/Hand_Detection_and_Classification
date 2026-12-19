#include "get_data.h"
#include <dlib/matrix.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;
const int col = 18;

int get_data::getRow(const std::string& filename) {
    ifstream myFile(filename);
    if (myFile.is_open()) {
        int row = 0;
        string line;
        while (getline(myFile, line)) {
            row += 1;
        }
        return row;
    }
    else {
        return 0;
    }

    myFile.close();
}

// next time use, push_back, allows to add value to vector without needing to know exact size

Data get_data::readCSV(const std::string& filename) {
    Data d;

    ifstream myFile(filename);
    if (myFile.is_open()) {
        const int row = getRow(filename);
        // cout << "row" << row << endl;

        vector<string> signs(row);
        vector<Sample> m(row, Sample(col));
        // dlib::matrix<float> m(row,col);

        string line;
        int row_counter = 0;
        while (getline(myFile, line)) {// to read csv https://www.youtube.com/watch?v=LfiQj_X-pkA
            // cout << line << endl;
            stringstream ss(line);
            
            string element;
            getline(ss, element, ',');
            // cout << element << endl;
            signs[row_counter] = element;
            
            string value;
            int col_counter = 0;
            while (getline(ss, value, ',')) {
                // cout << row_counter << ", " << col_counter << " : " << value << endl;
                // m(row_counter, col_counter) = stof(value);
                m[row_counter](col_counter) = stof(value);
                col_counter += 1;
            }
            row_counter +=1;
        }
        d.y = signs;
        d.X = m;
    }
    myFile.close();

    return d;
}