/*
    * File:         common.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <iostream>
#include <filesystem>

#include "common/structs.hpp"

using namespace std;

string insert_filename_suffix(const string& filename, const string& suffix)
{
    const filesystem::path path(filename);
    const string extension = path.extension().string();
    const string name = path.stem().string() + suffix + extension;
    return (path.parent_path() / name).string();
}