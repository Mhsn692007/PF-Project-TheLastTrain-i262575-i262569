#ifndef UTIL_H
#define UTIL_H

// Helper utilities for clamping, string comparisons, and screen control
int clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char* str);
bool stringEquals(const char* a, const char* b);
void printHeader(const char* title);
int stringToInt(const char* str);
int stringLength(const char* str);
int stringCompare(const char* a, const char* b);
char* stringFindChar(char* str, char ch);
void clearScreen();

#endif // UTIL_H
