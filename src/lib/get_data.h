#pragma once
#include <dlib/matrix.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using Sample = dlib::matrix<double, 0, 1>;

struct Data
{
    std::vector<std::string> y;
    std::vector<Sample> X;
    // dlib::matrix<float> mat;
};

class get_data { // stand for prep data
public:
    int getRow(const std::string& filename);
    Data readCSV(const std::string& filename); 
};

