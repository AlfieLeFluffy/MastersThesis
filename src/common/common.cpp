/*
    * File:         common.cpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#include <filesystem>

#include "common/common.hpp"

using namespace std;

/*
*   Inserts additional suffix text before file type suffix.
*
*   @param filename Pointer to a string filename 
*   @param suffix Input text to be added
*
*   @return New filename with the added suffix. 
*/
string insert_filename_suffix(const string& filename, const string& suffix)
{
    const filesystem::path path(filename);
    const string extension = path.extension().string();
    const string name = path.stem().string() + suffix + extension;
    return (path.parent_path() / name).string();
}

/*
*   Checks if the input is a power of two.
*
*   @param value A size_t value to check.
* 
*   @return true if value is a power of two or false otherwise.
*/
bool check_power_two(size_t value)
{
    return value != 0 && (value & (value - 1)) == 0;
}