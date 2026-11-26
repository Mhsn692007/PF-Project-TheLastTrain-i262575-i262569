#include "util.h"
#include <iostream>
#include <cstring>
#include <cstdlib>

// Forces val to stay within the range [minVal, maxVal]
int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal)
        return minVal;
    if (val > maxVal)
        return maxVal;
    return val;
}

// Removes leading and trailing spaces and tabs from a C-string in place
void trimWhitespace(char* str)
{
    if (str == nullptr)
        return;

    // Find the first non-whitespace character from the left
    int start = 0;
    while (str[start] == ' ' || str[start] == '\t' || str[start] == '\r' || str[start] == '\n')
        start++;

    // Find the last non-whitespace character from the right
    int end = (int)strlen(str) - 1;
    while (end >= start && (str[end] == ' ' || str[end] == '\t' || str[end] == '\r' || str[end] == '\n'))
        end--;

    // Shift the trimmed content to the beginning of the string
    int i = 0;
    while (start <= end)
    {
        str[i] = str[start];
        i++;
        start++;
    }
    str[i] = '\0';
}

// Returns true if two C-strings are exactly identical, false otherwise
bool stringEquals(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr)
        return false;
    return strcmp(a, b) == 0;
}

// Prints a styled header with a title surrounded by dashes
void printHeader(const char* title)
{
    std::cout << "\n";
    std::cout << "==========================================\n";
    std::cout << "  " << title << "\n";
    std::cout << "==========================================\n";
}

// Clears the console screen
void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}