/*
 * File: extendedBoggle.cpp
 * ----------------------------
 * This program plays an interactive game of boggle with the user, where they are given a grid of
 * characters and is tasked with finding words at least 4 letters long from the dictionary which can
 * be formed by moving between adjacent tiles either side-to-side, up-down or diagonally. The user 
 * can decide to generate a random board or manually input the board characters, then they take 
 * their turn, entering guesses that are alotted points based on their length. Once the user want to
 * stop guessing, the computer takes its turn, generating all the possible
 * valid words of at least length 4 which could be produced using the current board, and awarding
 * points to the computer score accordingly. If the user did not find all the words, i.e. match the
 * computer's score, then they lose and can either play another round or exit.
 * ----------------------------
 * Extra Features:
 * 1. Plays sounds according to action and mood of event: dice-rattle for making a new board, 
 * "Excellent" for if the user wins, "That's pathetic" for if they lose, tinkerbell for when the user finds a new word, whoops for when the user puts in an invalid
 * input (along with an error message), and tweetle for the computer's turn score calculation.
 * - Relevant lines: 90,93,96,99,120, 173, 178,183, 205, 207, 288, 323
 *
 * 2.Super big boggle, plays boggle with 6x6 board
 * -Relevant lines: 305,306, 309, 210
 */
#include "boggle.h"
#include <cmath>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "console.h"
#include "filelib.h"
#include "grid.h"
#include "lexicon.h"
#include "random.h"
#include "set.h"
#include "shuffle.h"
#include "simpio.h"
#include "strlib.h"
#include "vector.h"
#include "gui.h"
using namespace std;

// function prototype declarations
void intro();
void playRound(Lexicon& dictionary);
void displayStats(string whoseTurn, Set<string>& words, int score);
bool isValidEntry(string word, Set<string>& humanWords, Lexicon& dictionary);
bool humanWordSearch(Grid<char>& board, string word);
bool humanWordSearchHelper(Grid<char>& board, string word, Grid<bool>& marked, int r, int c);
int humanTurn(Grid<char>& board, Set<string>& humanWords, Lexicon& dictionary);
void cwsHelper(Grid<char>& board, Grid<bool>& marked, Lexicon& dictionary, Set<string>& humanWords, Set<string>& allWords, int r, int c, string str);
int wordScore (string word);
int computerScore(Set<string>& computerWords, int humanScore);
Grid<char> makeBoard();
string getBoardLetters(int numCubes);
int computerTurn(Grid<char>& board, Set<string>& computerWords);
const int FOUR_LETTER_SCORE = 1;
const int FIVE_LETTER_SCORE = 2;
const int SIX_LETTER_SCORE = 3;
const int SEVEN_LETTER_SCORE = 5;
const int OVER_SEVEN_LETTERS_SCORE = 11;


int main() {
    gui::initialize();
    intro();
    Lexicon dictionary(toUpperCase(DICTIONARY_FILE)); // read in dictionary file
    playRound(dictionary);
    while(getYesOrNo("\nPlay again?", "Please type a word that starts with 'Y' or 'N'.")) {
        // while user wants to play again, initiate round
        gui::initialize();
        playRound(dictionary);
    }
    cout << "Have a nice day." << endl; // exiting message
    return 0;
}

/*
 * Function: playRound
 * Usage: playRound(dictionary);
 * -----------------------------
 * Plays a new round of boggle with a fresh board - the user takes their turn, then the computer
 * does, their scores are compared and the winner is declared for that round with the relevant output
 * message. Takes in the dictionary as a parameter, passed by reference for efficiency, for checking
 * possible boggle words.
 */
void playRound(Lexicon& dictionary) {
    Grid<char> board = makeBoard();
    gui::clearHighlighting(); // refreshing board for each call
    Set<string> humanWords;
    int humanScore = humanTurn(board, humanWords, dictionary);
    cout << "It's my turn!" << endl;
    Set<string> computerWords = computerWordSearch(board, dictionary, humanWords);
    int computerScore = computerTurn(board, computerWords);
    if(computerScore > humanScore) {
        gui::playSound("thats-pathetic.wav");
        cout << "Ha ha ha, I destroyed you. Better luck next time, puny human!" << endl;
    } else {
        gui::playSound("excellent.wav");
        cout << "WOW, you defeated me! Congratulations!" << endl;
    }
}

/* Function: computerTurn
 * Usage: computerTurn(board, computerWords, dictionary);
 * ------------------------------------------------
 * Plays the computer's turn for this round, finding all possible words on the current board and
 * updating the score accordingly, then returning the computer's score as an integer.
 * For parameters, the board is passed by reference for efficiency, and the set of computerWords guessed
 * so far so it can be updated with each correct guess.
 */
int computerTurn(Grid<char>& board, Set<string>& computerWords) {
    int computerScore = 0;
    for(string word : computerWords) {
        computerScore += wordScore(word);
        gui::setScore("computer", computerScore);
        gui::recordWord("computer", word);
    }
    displayStats("computer", computerWords, computerScore);
    gui::playSound("tweetle.wav");
    return computerScore;
}

/* Function: humanTurn
 * Usage: humanTurn(board, humanWords, dictionary);
 * ------------------------------------------------
 * Plays the user's turn for this round, allowing them to enter words as guesses until they indicate the end of their turn
 * by pressing enter. Checks if each guess is valid, updating the score accordingly and returning their overall score as an
 * integer. For parameters, the board and dictionary are passed by reference for efficiency, and the set of humanWords guessed
 * so far so it can be updated with each correct guess.
 */

int humanTurn(Grid<char>& board, Set<string>& humanWords, Lexicon& dictionary) {
    cout << endl << "It's your turn!" << endl;
    int currScore = 0;
    bool done = false;
    displayStats("human", humanWords, currScore);
    while(!done) { // play the user's turn until they hit enter to stop
        string word = toUpperCase(getLine("Type a word (or Enter to stop): "));
        if(word.size() == 0) {
            done = true;
        }
        else {
            if(isValidEntry(word, humanWords, dictionary)) {
                if(humanWordSearch(board, word)) { // check if the valid entry can be formed
                    currScore += wordScore(word);
                    gui::setScore("human", currScore);
                    gui::recordWord("human", word);

                    humanWords.add(word); // update user's correctly guessed words
                    cout << endl;
                       displayStats("human", humanWords, currScore);
                    gui::clearHighlighting();
                }
            }
        }
        cout << endl;
    }
    return currScore;
}

/* Function: isValidEntry
 * Usage: isValidEntry(word, humanWords, dictionary);
 * --------------------------------------------------
 * This boolean function returns true if the user's entry for their word guess is valid, meaning it
 * is at least the minimum word length, is found in the dictionary, and has not already been guessed
 * by the user. If not, it displays the relevant alert to the user, and returns false. Takes in the
 * user's word guess as a parameter passed by value since it is not altered, and takes in the set of
 * already guessed words and the dictionary, both passed by reference for efficiency.
 */
bool isValidEntry(string word, Set<string>& humanWords, Lexicon& dictionary) {
    if(!dictionary.contains(word)) {
         gui::playSound("whoops.wav");
        cout << "That word is not found in the dictionary.";
        return false;
    }
    if(word.size() < MIN_WORD_LENGTH) {
         gui::playSound("whoops.wav");
        cout << "The word must have at least " << MIN_WORD_LENGTH << " letters.";
        return false;
    }
    if(humanWords.contains(word)) {
         gui::playSound("whoops.wav");
        cout << "You have already found that word.";
        return false;
    } else {
        return true;
    }
}

/*
 * Function: humanWordSearch
 * Usage:humanWordSearch(board, word);
 * -----------------------------------
 * This method returns whether the word guessed by the user is a valid guess (returning true if so) and updating
 * the player's score accordingly. If the user's word is an invalid input, meaning not in the dictionary or not of
 * the specified minimum length, then the method returns false, and if it meets the guess requirements then it calls
 * a helper function to check whether the word can be formed on the board.
 */
bool humanWordSearch(Grid<char>& board, string word) {
    for(int r = 0; r < board.numRows(); r++) {
        for(int c = 0; c < board.numCols(); c++) {
            Grid<bool> marked(board.numRows(), board.numCols());
            if(humanWordSearchHelper(board, word, marked, r, c)) { // valid guess that can be made from board
                gui::playSound("tinkerbell.wav");
                cout << "You found a new word! " << "\"" << word << "\""  <<endl;
                return true;
            }
        }
    }
    return false;
}

/*
* Function: humanWordSearchHelper
* Usage: humanWordSearchHelper(board, word, marked, r, c);
* --------------------------------------------------------------
* This recursive helper method checks whether the user's guessed word can actually be formed by linking
* neighbouring tiles on the current board, updating the user's score accordingly. Assumes the
* user has entered a word starting with a letter which exists somewhere on the board, goes to
* this letter's square and checks what valid words can be formed from going down the letter paths
* of its respective neighbours, highlighting the squares being searched along the way and
* unhighlighting if the square'sletter is not a correct potential path to go down, or does not
* exist in the final word. Takes in the letter board and its matching grid of booleans tracking
* marked squares as parameters passed by reference so that changes to these persist, the word
* guessed by the user passed by value so that the full guessed word is preserved, and the starting
* letter cube row and column. Returns true if the guess is a valid word that can be formed on
* the board, or false if not.
*/
bool humanWordSearchHelper(Grid<char>& board, string word, Grid<bool>& marked, int r, int c) {
    if(word.length() == 0) {  // base case 1: we have processed the whole word and correctly found it exists in the board
        return true;
    }
    if(toUpperCase(word[0]) != board[r][c]) { // base case 2: if first word letter and tile letter do not match, cannot be correct
        return false;
    }
    if(marked[r][c]) { // base case 3: if tile has already been visited, don't check it again
        return false;
    }
    gui::setHighlighted(r, c, true);
    marked[r][c] = true; // mark current letter as visited
    for(int i = r -1; i <= r+1; i++) { // check neighbours
        for(int j = c -1; j <= c+1; j++){
            if(i == r && j == c) {
                continue;
            }
            if(!board.inBounds(i,j)) { // don't check coordinate if not on the board
                continue;
            }
            if(humanWordSearchHelper(board, word.substr(1), marked, i, j)) { // recurse
                return true;
            }
        }
    } // now "unchoose"
    gui::setHighlighted(r, c, false);
    marked[r][c] = false;
    return false; // couldn't make word starting from this particular letter
}

// Prints a welcome message that introduces the program to the user.
void intro() {
    cout << "Welcome to CS 106B Boggle!" << endl;
    cout << "This game is a search for words on a 2-D board of letter cubes." << endl;
    cout << "The good news is that you might improve your vocabulary a bit." << endl;
    cout << "The bad news is that you're probably going to lose miserably to" << endl;
    cout << "this little dictionary-toting hunk of silicon." << endl;
    cout << "If only YOU had 16 gigs of RAM!" << endl;
    cout << endl;
    getLine("Press Enter to begin the game ...");
}

/*
 * Function: getBoardLetters
 * Usage: getBoardLetters(numCubes);
 * ---------------------------------
 * Returns the string of letters to fill the boggle board with, taking in the number of cubes it has to
 * pick letters for as a parameter passed by value since it does not change. Handles both cases for if
 * the user wants a randomly generated board or to manually enter their own board, shuffling the cubes as
 * necessary.
 */
string getBoardLetters(int numCubes) {
    string input;
    // input for manually created board
    cout << endl;
    if(!getYesOrNo("Generate a random board? ", "\nPlease type a word that starts with 'Y' or 'N'.")) {
        input = toUpperCase(getLine("Type the 16 letters on the board: "));
        while(input.size() != numCubes) {
            gui::playSound("whoops.wav");
            cout << "Invalid board string. Try again." << endl;
            input = toUpperCase(getLine("Type the 16 letters on the board: "));
        }
    } else { // input from given letter cubes
        shuffle(LETTER_CUBES);
        for(string currCube : LETTER_CUBES) {
            currCube = shuffle(currCube);
            input += currCube[0];
        }
    }
    return input; // string of characters to use for board
}

/*
 * Function: makeBoard
 * Usage: makeBoard();
 * -------------------
 * Makes the boggle board for the user by taking in the string of characters to fill it with from getBoardLetters,
 * putting those into a correctly sized grid and printing the board to both the GUI and console. Returns the completed
 * board.
 */
Grid<char> makeBoard() {
    Grid<char> board(BOARD_SIZE_MAX, BOARD_SIZE_MAX);
    int numCubes = BOARD_SIZE_MAX*BOARD_SIZE_MAX; // establish board dimensions
    string input = getBoardLetters(numCubes); // get letters to fill the board with
    int cubeIndex = 0;
    for( int row = 0; row < BOARD_SIZE_MAX; row++) {
        for(int col = 0; col < BOARD_SIZE_MAX; col++) {
            board[row][col] = input[cubeIndex];
            cout << board[row][col]; // print board letters to console
            cubeIndex++;
        }
        cout << endl;
    }
    gui::playSound("dice-rattle.wav");
    gui::labelCubes(board);
    return board;
}

/*
 * Function: displayStats
 * Usage: displayStats(whoseTurn, words, score);
 * ---------------------------------------
 * Prints out the user or computer's current game statistics, which include their already guessed words and current score. Takes in
 * whose turn it is ("human" or "computer"), the set of previous guesses as a parameter passed by reference for efficiency, and the
 * score passed by value since it does not change in this function.
 */
void displayStats(string whoseTurn, Set<string>& words, int score) {
    if(whoseTurn == "human") {
        cout <<"Your words: "
             << words.toString()
             << endl;
        cout << "Your score: "
             << score
             << endl;
    } else {
        cout << "My words: "
             << words.toString()
             << endl;
        cout << "My score: "
             << score
             << endl;
    }
}

/*
 * Function: wordScore
 * Usage: wordScore(word);
 * -----------------------
 * This method returns, as an integer, how many points should be added to the score for
 * this correctly guessed word based on its length. Only specifies points for correct words of
 * at least the minimum specified length since prior checks ensure this. Since the point
 * assignments are the same for the computer and human user, to avoid redundancy this method
 * is utilized by both.
 */
int wordScore (string word) {
    Map<int, int> scores;
    scores[4] = FOUR_LETTER_SCORE;
    scores[5] = FIVE_LETTER_SCORE;
    scores[6] = SIX_LETTER_SCORE;
    scores[7] = SEVEN_LETTER_SCORE;
    if(word.length() > 7) {
        return OVER_SEVEN_LETTERS_SCORE;
    } else {
        return scores[word.length()];
    }
}

/*
 * Function: computerWordSearch
 * Usage: computerWordSearch(board, dictionary, humanWords);
 * ---------------------------------------------------------
 * Completes the computer word search for all possible valid words to be made from the current boggle board,
 * returning all possibilities as a set of strings. Takes in the board, dictionary and set of human's guesses
 * as parameters passed by reference for efficiency.
 */
Set<string> computerWordSearch(Grid<char>& board, Lexicon& dictionary, Set<string>& humanWords) {
    // get character at r,c, from this char what words can I generate, look at neighbours and all the next chars avail, see whether chars available next match any chars in list
    Set<string> allWords; // stores all potential valid words to be returned
    Grid<bool> marked(board.numRows(), board.numCols());    // tracks visited squares
    // loop through each letter in board finding potential valid words with it as the starting letter
    for(int r = 0; r < board.numRows(); r++) {
        for(int c = 0; c < board.numCols(); c++) {
            string str;     // string for building up potential word
            marked[r][c] = true;
            cwsHelper(board, marked, dictionary, humanWords, allWords, r, c, str);  // explore
            marked[r][c] = false;   // unchoose
        }
    }
    return allWords;
}

/*
 * Function: cwsHelper
 * Usage: cwsHelper(board, marked, dict, humanWords, allWords, r, c, str);
 * -----------------------------------------------------------------------
 * This helper function performs the recursive part of the computerWordSearch, updating the computer's score accordingly as
 * it finds each possible word that can be made from the current boggle board. For parameters, takes in the board, dictionary and
 * the set of correct guesses from the human passed by reference for efficiency, takes the set of all possible words and grid of
 * booleans for already visited letters passed by reference since these are updated within the function, and the string to build up
 * as potential words along with its starting row and column, passed by value since they are just needed as beginning points.
 */
void cwsHelper(Grid<char>& board, Grid<bool>& marked, Lexicon& dict, Set<string>& humanWords, Set<string>& allWords, int r, int c, string str) {
    str += board[r][c];  // store first letter for potential word
    if(str.length() >= MIN_WORD_LENGTH) { // ensure valid word length
        // base case 1: correctly found a valid word
        if(dict.contains(str) && !humanWords.contains(str) && !allWords.contains(str)) {
            allWords.add(str);
            gui::setScore("computer", wordScore(str));             // update computer score
        }
    }
    if(!dict.containsPrefix(str)) {// base case 2: current letter path does not form a real word, so stop
        return;
    }
    for(int i = r-1; i <= r+1; i++) {
        for(int j = c-1; j <= c+1; j++) {
            // ensure square is a valid neighbour for current letter and has not already been visited
            if(board.inBounds(i, j) && !marked[i][j]) {
                marked[i][j] = true;
                // go down this letter path to see if real word can be formed, e.g. explore
                cwsHelper(board, marked, dict, humanWords, allWords, i, j, str);
                marked[i][j] = false;   // unchoose
            }
        }
    }
}
