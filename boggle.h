/*
 * This file declares the prototypes for the required functions.
 */

#ifndef _boggle_h
#define _boggle_h

#include <string>
#include "grid.h"
#include "lexicon.h"
#include "set.h"
#include "vector.h"
#include "boggleconstants.h"


// function prototype declarations
// (DO NOT CHANGE THESE HEADINGS; functions must match EXACTLY)

Set<std::string> computerWordSearch(Grid<char>& board, Lexicon& dictionary,
                                    Set<std::string>& humanWords);
bool humanWordSearch(Grid<char>& board, std::string word);

//  Needed prototypes added at the top of .cpp file


#endif // _boggle_h

/*
 * !!! DO NOT MODIFY THIS FILE !!!
 * !!! DO NOT MODIFY THIS FILE !!!
 * !!! DO NOT MODIFY THIS FILE !!!
 */
