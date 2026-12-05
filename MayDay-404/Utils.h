#ifndef UTILS_H
#define UTILS_H

#include <string>
using namespace std;

// inner width of all the boxes we print on screen
const int BOX_WIDTH = 72;

// string helpers (we wrote these ourselves because STL algorithms are not allowed)
string trimText(const string& text);
string toLowerText(const string& text);
string toUpperText(const string& text);
bool equalsIgnoreCase(const string& a, const string& b);
bool startsWithIgnoreCase(const string& text, const string& prefix);
bool containsText(const string& text, const string& part);
bool containsChar(const string& text, char c);
bool parseInt(const string& text, int& value);
string intToText(int value);
string twoDigits(int value);
string signedText(int value);
string decimalText(int top, int bottom);
int splitLine(const string& line, char delimiter, string parts[], int maxParts);
string padRight(const string& text, int width);
string repeatChar(char c, int count);

// misc helpers
int randomBetween(int low, int high);
string todayDate();
int dateKey(const string& date);
string readLine(const string& prompt);

// sector name helpers
string shortName(const string& sectorName);
string sectorTag(const string& sectorName);

// box drawing
void printBorder();
void printBoxLine(const string& text);
void printBoxTitle(const string& title);

#endif
