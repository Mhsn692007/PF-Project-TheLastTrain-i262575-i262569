#include "util.h"
#include <iostream>
#include <cstdlib>

// Returns the number of characters in a string before the null terminator
int stringLength(const char* str)
{
    int count = 0;
    while (str[count] != '\0')
        count++;
    return count;
}

// Compares two strings character by character
// Returns 0 if identical, non-zero if different
int stringCompare(const char* a, const char* b)
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0')
    {
        if (a[i] != b[i])
            return a[i] - b[i];
        i++;
    }
    return a[i] - b[i];
}

// Finds a character in a string and returns a pointer to it
// Returns nullptr if not found
char* stringFindChar(char* str, char ch)
{
    int i = 0;
    while (str[i] != '\0')
    {
        if (str[i] == ch)
            return &str[i];
        i++;
    }
    return nullptr;
}

// Converts a string of digits to an integer
// Handles negative numbers with leading minus sign
int stringToInt(const char* str)
{
    int result = 0;
    int sign   = 1;
    int i      = 0;

    // Skip leading spaces
    while (str[i] == ' ')
        i++;

    // Handle negative sign
    if (str[i] == '-')
    {
        sign = -1;
        i++;
    }

    // Convert each digit character to its integer value
    while (str[i] >= '0' && str[i] <= '9')
    {
        result = result * 10 + (str[i] - '0');
        i++;
    }

    return result * sign;
}

// Forces val to stay within the range [minVal, maxVal]
int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal)
        return minVal;
    if (val > maxVal)
        return maxVal;
    return val;
}

// Removes leading and trailing spaces and tabs from a string in place
void trimWhitespace(char* str)
{
    if (str == nullptr)
        return;

    // Find first non-whitespace character from the left
    int start = 0;
    while (str[start] == ' ' || str[start] == '\t' || str[start] == '\r' || str[start] == '\n')
        start++;

    // Find last non-whitespace character from the right
    int end = stringLength(str) - 1;
    while (end >= start && (str[end] == ' ' || str[end] == '\t' || str[end] == '\r' || str[end] == '\n'))
        end--;

    // Shift trimmed content to the beginning of the string
    int i = 0;
    while (start <= end)
    {
        str[i] = str[start];
        i++;
        start++;
    }
    str[i] = '\0';
}

// Returns true if two strings are exactly identical
bool stringEquals(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr)
        return false;
    return stringCompare(a, b) == 0;
}

// Prints a styled header to the console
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