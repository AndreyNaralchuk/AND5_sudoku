//-----------------------------------------------------------------------
// Sudoku / Andrey Naralchuk 2019-09-11
//-----------------------------------------------------------------------
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <vector>
#include <time.h>
#include <algorithm>

using namespace std;

std::vector<char> gl_V[9][9];

std::string gl_file_name;
std::string gl_iterations_str;

bool  gl_help = false;
bool  gl_guessed_solution = false;

bool  gl_I[9][9];
char  gl_M[9][9];
char  gl_ID = 0; // calculation ID in calculation tree
char  gl_max_new_ID = 0;
char  gl_max_reserved_ID = 100;

struct gl_calc_stack{

 char id;
 bool is_stable = false;
 char gl_M[9][9];
 bool gl_I[9][9];
 std::vector<char> gl_V[9][9];
 char gl_decision[3];  // 0-i in gl_V; 1-j in gl_V; 2-d value from gl_V[i][j];
 int  calc_decision = -1; // possible:
        // -1 - not checked or calculated yet
        // 1 - middle solution and no iterations
        // 2 - end solution and unsolved variant
        // 3 - end solution SOLVED

 gl_calc_stack* parent_id = NULL; // tree will be created to find solution of the middle calculations 
 std::vector<gl_calc_stack> child_ids;

};
std::vector<gl_calc_stack> gl_V_calc_stack;

char* block_to_coordinates(char p_num_block) {
 // block number could be this
 // 123
 // 456
 // 789
 char ret[4];

 char i_0 = 0;
 char i_i = 0;
 char j_0 = 0;
 char j_j = 0;

 switch (p_num_block)
 {
 case 1:
  i_0 = 0;
  i_i = 2;
  j_0 = 0;
  j_j = 2;
  break;
 case 2:
  i_0 = 0;
  i_i = 2;
  j_0 = 3;
  j_j = 5;
  break;
 case 3:
  i_0 = 0;
  i_i = 2;
  j_0 = 6;
  j_j = 8;
  break;
 case 4:
  i_0 = 3;
  i_i = 5;
  j_0 = 0;
  j_j = 2;
  break;
 case 5:
  i_0 = 3;
  i_i = 5;
  j_0 = 3;
  j_j = 5;
  break;
 case 6:
  i_0 = 3;
  i_i = 5;
  j_0 = 6;
  j_j = 8;
  break;
 case 7:
  i_0 = 6;
  i_i = 8;
  j_0 = 0;
  j_j = 2;
  break;
 case 8:
  i_0 = 6;
  i_i = 8;
  j_0 = 3;
  j_j = 5;
  break;
 case 9:
  i_0 = 6;
  i_i = 8;
  j_0 = 6;
  j_j = 8;
  break;
 }
 ret[0] = i_0;
 ret[1] = i_i;
 ret[2] = j_0;
 ret[3] = j_j;

 return ret;
}
void log_print_matrix(char* p_message, char p_M[9][9]) {

 printf(p_message);

 for (char i = 0; i < 9; i++) {
  for (char j = 0; j < 9; j++) {
   if (p_M[i][j] == 0)
    printf(" ");
   else
    printf("%i ", p_M[i][j]);
   if (j == 2 || j == 5)
    printf("| ");
  }
  printf("\n");
  if (i == 2 || i == 5)
   printf("---------------------\n");
 }
}

bool is_row_contains(char p_searched, char p_row) {
 for (char j = 0; j < 9; j++)
  if (gl_M[p_row][j] == p_searched)
   return true;

 return false;
}
bool is_col_contains(char p_searched, char p_col) {
 for (char i = 0; i < 9; i++)
  if (gl_M[i][p_col] == p_searched)
   return true;

 return false;
}
bool is_block_contains(char p_searched, char i, char j) {

 char i_x1 = 0;
 char i_x2 = 0;
 char j_y1 = 0;
 char j_y2 = 0;

 if (i < 3) {
  i_x1 = 0;
  i_x2 = 3;
 }
 else if (i < 6) {
  i_x1 = 3;
  i_x2 = 6;
 }
 else {
  i_x1 = 6;
  i_x2 = 9;
 }

 if (j < 3) {
  j_y1 = 0;
  j_y2 = 3;
 }
 else if (j < 6) {
  j_y1 = 3;
  j_y2 = 6;
 }
 else {
  j_y1 = 6;
  j_y2 = 9;
 }

 for (char i_i = i_x1; i_i < i_x2; i_i++)
  for (char j_j = j_y1; j_j < j_y2; j_j++)
   if (gl_M[i_i][j_j] == p_searched)
    return true;

 return false;
}
bool is_V_contains(std::vector<char> p_V, char p_value) {

 std::vector<char>::iterator it = std::find(p_V.begin(), p_V.end(), p_value);

 if (it != p_V.end())
  return true;
 else
  return false;

}
char do_V_del_char(int p_i, int p_j, char p_value) {
 char res = 0;
 std::vector<char>::iterator it = std::find(gl_V[p_i][p_j].begin(), gl_V[p_i][p_j].end(), p_value);
 if (it != gl_V[p_i][p_j].end()) {
  gl_V[p_i][p_j].erase(it);
  res++;
 }
 return res;
}
void attach_correction(char p_i, char p_j, char p_char) {
 gl_M[p_i][p_j] = p_char;
 gl_I[p_i][p_j] = true;
 gl_V[p_i][p_j].clear();
}

void step_1_1_clear_gl_V() {
 for (char i = 0; i < 9; i++) {
  for (char j = 0; j < 9; j++) {
   gl_V[i][j].clear();
  }
 }
}
void step_1_1_fill_gl_V() {
 for (char inew = 1; inew < 10; inew++) {
  for (char i = 0; i < 9; i++) {
   for (char j = 0; j < 9; j++) {
    if (!gl_I[i][j]) {
     bool is_row = is_row_contains(inew, i);
     bool is_col = is_col_contains(inew, j);
     bool is_block = is_block_contains(inew, i, j);
     if (!is_row && !is_col && !is_block) {
      gl_V[i][j].push_back(inew);
     }
    }
   }
  }
 }
}
bool step_1_1_check_block(char p_num_block, char p_char) {
 // block number could be this
 // 123
 // 456
 // 789
 char* coord = block_to_coordinates(p_num_block);
 char i_0 = coord[0];
 char i_i = coord[1];
 char j_0 = coord[2];
 char j_j = coord[3];
 int meet_count = 0;
 int modif = 0;

 char count = 0;
 char last_i = 0;
 char last_j = 0;
 for (char i = i_0; i <= i_i; i++)
  for (char j = j_0; j <= j_j; j++) {
   count = is_V_contains(gl_V[i][j], p_char);
   if (count > 0) {
    last_i = i;
    last_j = j;
   }
   meet_count = meet_count + count;
  }
 if (meet_count == 1) {
  attach_correction(last_i, last_j, p_char);
  modif++;
 }

 return modif;
}
int step_1_1_check_corrections() {

 int modif = 0;

 for (char n_block = 1; n_block < 10; n_block++) {
  for (char inew = 1; inew < 10; inew++) {
   modif = modif + step_1_1_check_block(n_block, inew);
  }
 }
 return modif;
}
int step_1_1() {

 int has_something = 1;
 int modifs = 0;

 while (has_something > 0) {

  step_1_1_clear_gl_V();
  step_1_1_fill_gl_V();

  has_something = step_1_1_check_corrections();
  modifs = modifs + has_something;

 }

 return modifs;
}

char step_2_1_num_contained_in_block(char p_num_block, char p_char) {
 // block number could be this
 // 123
 // 456
 // 789
 char meet_count = 0;
 char* coord = block_to_coordinates(p_num_block);
 char i_0 = coord[0];
 char i_i = coord[1];
 char j_0 = coord[2];
 char j_j = coord[3];

 char count = 0;
 char last_i = 0;
 char last_j = 0;
 for (char i = i_0; i <= i_i; i++)
  for (char j = j_0; j <= j_j; j++) {
   if (gl_M[i][j] == p_char)
    return 0;
   count = is_V_contains(gl_V[i][j], p_char);
   if (count > 0) {
    last_i = i;
    last_j = j;
   }
   meet_count = meet_count + count;
  }

 return meet_count;
}
int step_2_1_do_correction(char* p_coord, char p_char) {

 int modifs = 0;
 char first[2];
 char second[2];

 first[0] = p_coord[0];
 first[1] = p_coord[1];
 second[0] = p_coord[2];
 second[1] = p_coord[3];

 char x1;
 char x2;
 if (first[0] == second[0]) {
  char row = first[0];
  x1 = first[1];
  x2 = second[1];

  for (char i = 0; i < 9; i++) {
   if (i != x1 && i != x2)
    if (is_V_contains(gl_V[row][i], p_char)) {
     modifs = modifs + do_V_del_char(row, i, p_char);
    }
  }
 }
 else if (first[1] == second[1]) {
  char col = first[1];
  x1 = first[0];
  x2 = second[0];
  for (char i = 0; i < 9; i++) {
   if (i != x1 && i != x2)
    if (is_V_contains(gl_V[i][col], p_char)) {
     modifs = modifs + do_V_del_char(i, col, p_char);
    }
  }
 }

 return modifs;
}
int step_2_1_if_they_are_in_one_line(char p_num_block, char p_char) {

 int modifs = 0;
 char* coord = block_to_coordinates(p_num_block);
 char i_0 = coord[0];
 char i_i = coord[1];
 char j_0 = coord[2];
 char j_j = coord[3];

 bool is_first = false;
 char first[2];
 char second[2];
 char count = 0;

 for (char i = i_0; i <= i_i; i++)
  for (char j = j_0; j <= j_j; j++) {
   count = is_V_contains(gl_V[i][j], p_char);
   if (count == 1) {
    if (!is_first) {
     first[0] = i;
     first[1] = j;
     is_first = true;
    }
    else {
     second[0] = i;
     second[1] = j;
    }
   }
  }

 int d0 = first[0];
 int d1 = first[1];
 int d2 = second[0];
 int d3 = second[1];

 char correct[4];
 correct[0] = d0;
 correct[1] = d1;
 correct[2] = d2;
 correct[3] = d3;

 modifs = modifs + step_2_1_do_correction(correct, p_char);

 return modifs;
}
int step_2_1() {

 char num = 0;
 int modifs = 0;

 for (char n_block = 1; n_block < 10; n_block++) {
  for (char inew = 1; inew < 10; inew++) {
   num = step_2_1_num_contained_in_block(n_block, inew);
   if (num == 2) {
    modifs = step_2_1_if_they_are_in_one_line(n_block, inew);
   }
  }
 }

 return modifs;
}

int step_2_2_fill_num_in_block(char p_num_block, char p_char) {
 // block number could be this
 // 123
 // 456
 // 789
 int modifs = 0;
 char* coord = block_to_coordinates(p_num_block);
 char i_0 = coord[0];
 char i_i = coord[1];
 char j_0 = coord[2];
 char j_j = coord[3];

 char count = 0;
 char last_i = 0;
 char last_j = 0;
 for (char i = i_0; i <= i_i; i++)
  for (char j = j_0; j <= j_j; j++) {
   if (gl_M[i][j] == p_char)
    return 0;
   count = is_V_contains(gl_V[i][j], p_char);
   if (count > 0) {
    attach_correction(i, j, p_char);
    modifs++;
   }
  }

 return modifs;
}
int step_2_2() {
 // check if vectors in block contains only 1 number
 int modifs = 0;
 char num = 0;
 for (char n_block = 1; n_block < 10; n_block++) {
  for (char inew = 1; inew < 10; inew++) {
   num = step_2_1_num_contained_in_block(n_block, inew);
   if (num > 0)
    if (num == 1) {
     modifs = modifs + step_2_2_fill_num_in_block(n_block, inew);
    }

  }
 }
 return 0;
}
int step_2_3() {
 // check if vector contains 1 value
 int modifs = 0;
 for (char i = 0; i < 9; i++)
  for (char j = 0; j < 9; j++) {
   if (gl_V[i][j].size() == 1) {
    attach_correction(i, j, gl_V[i][j].at(0));
    modifs++;
   }
  }

 return modifs;
}

std::vector<char> step_3_1_is_block_contains_3(char p_num_block) {
 char* coord = block_to_coordinates(p_num_block);
 char i_0 = coord[0];
 char i_i = coord[1];
 char j_0 = coord[2];
 char j_j = coord[3];
 char count = 0;

 std::vector<char> ret_V = {};

 for (char num = 1; num < 10; num++) {
  bool found = false;
  for (char i = i_0; i <= i_i; i++)
   for (char j = j_0; j <= j_j; j++)
    if (gl_M[i][j] == num)
     found = true;

  if (!found)
   ret_V.push_back(num);
 }
 return ret_V;
}
int step_3_1_correct_naked_pairs(char p_num_block, std::vector<char> p_vector) {

 int modifs = 0;
 char* coord = block_to_coordinates(p_num_block);
 char i_0 = coord[0];
 char i_i = coord[1];
 char j_0 = coord[2];
 char j_j = coord[3];
 char sea[2];

 char full_missing[81];
 char full_count = 0;
 std::vector<char> cleaned_v = {};
 // vectors to one array
 for (char i = i_0; i <= i_i; i++)
  for (char j = j_0; j <= j_j; j++)
   if (!gl_I[i][j]) {
    for (char c : gl_V[i][j]) {
     full_missing[full_count++] = c;
    }
   }

   // searching amount of each number in array
 for (char c : p_vector) {
  char count = 0;
  for (char i = 0; i < full_count; i++) {
   if (full_missing[i] == c)
    count++;
  }
  if (count == 2)
   cleaned_v.push_back(c);
 }

 // excluding one of double pairs, for example 1-5 and 5-1
 std::vector<std::string> v_pairs;
 for (char i : cleaned_v) {
  for (char j : cleaned_v) {
   if (i == j)
    continue;

   if (i < j) {
    sea[0] = i;
    sea[1] = j;
   }
   else {
    sea[0] = j;
    sea[1] = i;
   }
   if (std::find(v_pairs.begin(), v_pairs.end(), sea) == v_pairs.end()) {
    v_pairs.push_back(sea);
   }
  }
 }

 for (std::string i : v_pairs) {
  sea[0] = i[0];
  sea[1] = i[1];

  char char_1 = sea[0];
  char char1_i1 = -1;
  char char1_j1 = -1;
  char char1_i2 = -1;
  char char1_j2 = -1;
  char char_2 = sea[1];
  char char2_i1 = -1;
  char char2_j1 = -1;
  char char2_i2 = -1;
  char char2_j2 = -1;

  for (char i = i_0; i <= i_i; i++)
   for (char j = j_0; j <= j_j; j++)
    if (!gl_I[i][j]) {
     if (std::find(gl_V[i][j].begin(), gl_V[i][j].end(), char_1) != gl_V[i][j].end()) {
      if (char1_i1 == -1) {
       char1_i1 = i;
       char1_j1 = j;
      }
      else {
       char1_i2 = i;
       char1_j2 = j;
      }
     }
     if (std::find(gl_V[i][j].begin(), gl_V[i][j].end(), char_2) != gl_V[i][j].end()) {
      if (char2_i1 == -1) {
       char2_i1 = i;
       char2_j1 = j;
      }
      else {
       char2_i2 = i;
       char2_j2 = j;
      }
     }
    }

  if (char1_i1 == char2_i1 &&
   char1_j1 == char2_j1 &&
   char1_i2 == char2_i2 &&
   char1_j2 == char2_j2) {

   // cleaning the rest proposals for pair
   std::vector<char> v_del;
   for (char c : gl_V[char1_i1][char1_j1]) {
    if (c != char_1&&c != char_2)
     v_del.push_back(c);
   }

   for (char c : v_del) {
    do_V_del_char(char1_i1, char1_j1, c);
    modifs++;
   }

   v_del.clear();
   for (char c : gl_V[char1_i2][char1_j2]) {
    if (c != char_1&&c != char_2)
     v_del.push_back(c);
   }

   for (char c : v_del) {
      do_V_del_char(char1_i2, char1_j2, c);
    modifs++;
   }
  }
 }

 return modifs;
}
int step_3_1() {
 // excluding naked pairs
 int modifs = 0;
 for (char n_block = 1; n_block < 10; n_block++) {
  std::vector<char> not_filled = step_3_1_is_block_contains_3(n_block);
  modifs = modifs + step_3_1_correct_naked_pairs(n_block, not_filled);
 }
 return modifs;
}

void gl_fill_initial_indexes() {
 for (char i = 0; i < 9; i++)
  for (char j = 0; j < 9; j++)
   if (gl_M[i][j] != 0)
    gl_I[i][j] = true;
   else
    gl_I[i][j] = false;

}
void gl_copy_backup(gl_calc_stack* p_src, gl_calc_stack* p_dest) {
 for (char i = 0; i < 9; i++) {
  for (char j = 0; j < 9; j++) {
   p_dest->gl_M[i][j] = p_src->gl_M[i][j];
   p_dest->gl_I[i][j] = p_src->gl_I[i][j];
   p_dest->gl_V[i][j] = p_src->gl_V[i][j];
  }
 }
}
void gl_restore_matrix(gl_calc_stack* p_src) {
 for (char i = 0; i < 9; i++) {
  for (char j = 0; j < 9; j++) {
   gl_M[i][j] = p_src->gl_M[i][j];
   gl_I[i][j] = p_src->gl_I[i][j];
   gl_V[i][j] = p_src->gl_V[i][j];
  }
 }
}
bool gl_has_uncalculated_variants() {
 char i_max = gl_V_calc_stack.size();
 for (int i = 0; i < i_max; i++) {
  gl_calc_stack* stamp = &gl_V_calc_stack.at(i);
  if (stamp->calc_decision == -1)
   return true;
 }
 return false;
}
void gl_populate_middle_solutions() {
 char i_max = gl_V_calc_stack.size();
 for (int i = 0; i < i_max; i++) {
  gl_calc_stack* stamp = &gl_V_calc_stack.at(i);
  if (stamp->calc_decision == 1 && stamp->child_ids.size() == 0) {
   // gl_guess_stack in format <i,j,guessed_char> from gl_V matrix
   int modifs = 0;
   char smallest = 9;
   for (char i = 0; i < 9; i++)
    for (char j = 0; j < 9; j++) {
     if (!stamp->gl_I[i][j]) {
      char s_size = stamp->gl_V[i][j].size();
      if (s_size < smallest) {
       smallest = s_size;
      }
     }
    }
   char guessed_i = 0;
   char guessed_j = 0;
   for (char i = 0; i < 9; i++)
    for (char j = 0; j < 9; j++) {
     if (!stamp->gl_I[i][j]) {
      char s_size = stamp->gl_V[i][j].size();
      if (s_size == smallest) {
       guessed_i = i;
       guessed_j = j;
       i = 10;
       j = 10;
      }
     }
    }
   for (char char_var : stamp->gl_V[guessed_i][guessed_j]) {
    if (gl_max_new_ID >= gl_max_reserved_ID - 1)
     continue;

    // create childs for tree
    gl_V_calc_stack.push_back(gl_calc_stack());
    gl_calc_stack* new_stamp = &(gl_V_calc_stack.at(gl_V_calc_stack.size() - 1));

    new_stamp->id = ++gl_max_new_ID;
    new_stamp->parent_id = stamp;
    new_stamp->gl_decision[0] = guessed_i;
    new_stamp->gl_decision[1] = guessed_j;
    new_stamp->gl_decision[2] = char_var;
    new_stamp->calc_decision = -1;

    // modification for guessing
    gl_copy_backup(stamp, new_stamp);

    new_stamp->gl_M[guessed_i][guessed_j] = char_var;
    new_stamp->gl_I[guessed_i][guessed_j] = true;
    new_stamp->gl_V[guessed_i][guessed_j].clear();

    // modification for parent
    stamp->child_ids.push_back(*new_stamp);
    stamp->calc_decision = 1;

   }
  }
 }
}
void gl_prepare_calculation() {
 char i_max = gl_V_calc_stack.size() - 1;
 for (int i = i_max; i >= 0; i--) {
  gl_calc_stack* stamp = &gl_V_calc_stack.at(i);
  if (stamp->calc_decision == -1) {
   gl_ID = stamp->id;
   gl_restore_matrix(stamp);

   return;
  }
 }
}
void gl_do_calculation() {
 int modifs = 1;
 int prev_modifs = 0;
 bool has_to_do = true;

 while (has_to_do) {

  modifs = modifs + step_1_1();
  modifs = modifs + step_2_1();
  modifs = modifs + step_2_2();
  modifs = modifs + step_2_3();
  modifs = modifs + step_3_1();

  if (modifs == prev_modifs)
   has_to_do = false;
  else {
   prev_modifs = modifs;
   has_to_do = true;
   modifs = 0;
  }
 }
}
char gl_check_solution() {
 char res = 0;
 // 1 - middle solution and no iterations
 // 2 - end solution and unsolved variant
 // 3 - end solution SOLVED
 int missing = 0;
 for (char i = 0; i < 9; i++)
  for (char j = 0; j < 9; j++) {
   if (!gl_I[i][j])
    missing++;
  }

 if (missing == 0) // SOLVED
  return 3;

 if (missing > 3) // MIDDLE solution, needed decision for this branch
  return 1;

 if (missing <= 3) // UNSOLVED variant
  return 2;

 return res;
}
void gl_do_backup_root() {
 gl_V_calc_stack.push_back(gl_calc_stack());
 gl_calc_stack* stamp = &gl_V_calc_stack.at(0);
 stamp->id = 0;
 stamp->gl_decision[0] = 0;
 stamp->gl_decision[1] = 0;
 stamp->gl_decision[2] = 0;
 stamp->is_stable = true;
 stamp->calc_decision = -1;

 for (char i = 0; i < 9; i++) {
  for (char j = 0; j < 9; j++) {
   stamp->gl_M[i][j] = gl_M[i][j];
   stamp->gl_I[i][j] = gl_I[i][j];
   stamp->gl_V[i][j] = gl_V[i][j];
  }
 }
}
void gl_do_backup_matrixes(gl_calc_stack* p_stamp) {
 for (char i = 0; i < 9; i++) {
  for (char j = 0; j < 9; j++) {
   p_stamp->gl_M[i][j] = gl_M[i][j];
   p_stamp->gl_I[i][j] = gl_I[i][j];
   p_stamp->gl_V[i][j] = gl_V[i][j];
  }
 }
}
void gl_pre_calculation_actions() {
 char i_max = gl_V_calc_stack.size();
 for (int i = 0; i < i_max; i++) {
  gl_calc_stack* stamp = &gl_V_calc_stack.at(i);
  if (stamp->calc_decision == 1 && stamp->child_ids.size() == 0) {
   gl_populate_middle_solutions();
  }
 }
}
void gl_post_calculation_actions() {
 char solution = gl_check_solution();
 char i_max = gl_V_calc_stack.size();
 for (int i = 0; i < i_max; i++) {
  gl_calc_stack* stamp = &gl_V_calc_stack.at(i);
  if (stamp->id == gl_ID) {
   gl_do_backup_matrixes(stamp);
   stamp->calc_decision = solution;
  }
 }
}
void gl_print_result() {

 int sol_count = 0;
 char i_max = gl_V_calc_stack.size();
 for (int i = 0; i < i_max; i++) {
  gl_calc_stack* stamp = &gl_V_calc_stack.at(i);
  if (stamp->calc_decision == 3) {
   sol_count++;
   log_print_matrix("\n\nSolution matrix\n\n", stamp->gl_M);
  }
 }
 if (sol_count == 0) {
  if (i_max == gl_max_reserved_ID) {
   printf("\nNO SOLUTIONS. TOO SMALL AMOUNT OF NUMBERS IN INPUT FILE.\n");
  }
  else {
   printf("\nNO SOLUTIONS FOR THIS SUDOKU.\n");
  }
 }
 else {
  if (i_max == gl_max_reserved_ID)
   printf("\nFOUND AT LEAST %i SOLUTIONS.\nNOT ALL BRANCHES ARE CHECKED.", sol_count);
  else
   printf("\nFOUND %i SOLUTIONS.\n", sol_count);
 }

}
void gl_sudoku() {

 gl_V_calc_stack.reserve(gl_max_reserved_ID);
 gl_fill_initial_indexes();
 gl_do_backup_root();

 while (true) {
  gl_pre_calculation_actions();

  bool has_variants = gl_has_uncalculated_variants();
  if (!has_variants)
   break;

  gl_prepare_calculation();
  gl_do_calculation();
  gl_post_calculation_actions();

 }

 gl_print_result();
}

void gl_parsing_argv(int p_argc, char** p_argv) {

 std::string input_file("-input_file=");
 std::string help("-help");

 for (int i = 1; i < p_argc; i++) {
  std::string i_str(p_argv[i]);
  int pos_input_file = i_str.find(input_file);
  if (pos_input_file != -1) {
   gl_file_name.append(i_str, input_file.size(), i_str.length());
  }
  int pos_help = i_str.find(help);
  if (pos_help != -1) {
   gl_help = true;
  }
 }
}
void gl_read_input_file() {

 std::ifstream file(gl_file_name);
 if (file.is_open()) {

  int i = 0;
  std::string line;
  std::string unit;

  while (getline(file, line)) {
   for (char j = 0; j < 9; j++) {
    unit.append(line, j * 2, 1);
    char num = std::stoi(unit);
    gl_M[i][j] = num;
    unit.clear();
   }
   i++;
  }
  file.close();
 }

}
int main(int argc, char** argv) {

 gl_parsing_argv(argc, argv);

 if (gl_help) {
  printf("\nsudoku.exe -input_file=<input_file> -help\n");
  printf("\t-input_file for example contains following: \n");
  printf("\t\t1,7,0,2,0,0,0,0,4\n");
  printf("\t\t5,0,6,4,0,0,0,9,0\n");
  printf("\t\t0,0,0,0,5,0,8,0,0\n");
  printf("\t\t0,0,0,0,2,6,0,0,0\n");
  printf("\t\t7,0,2,0,0,0,9,0,8\n");
  printf("\t\t0,0,0,8,7,0,0,0,0\n");
  printf("\t\t0,0,1,0,6,0,0,0,0\n");
  printf("\t\t0,5,0,0,0,4,7,0,2\n");
  printf("\t\t2,0,0,0,0,9,0,6,1\n");

  return 0;
 }
 if (gl_file_name.size() == 0)
  return 0;

 gl_read_input_file();
 gl_sudoku();

 return 0;
}