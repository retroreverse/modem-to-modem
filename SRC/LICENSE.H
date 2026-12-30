/* LICENSE.H: constants of the activation check. DO NOT PUBLISH OR COMMIT.
 *
 * a, b, c, d: which digit of the registration number; *times: its factor; plus: a fixed amount. */

struct activation {
     struct {char a, b, times, c;} first;
     struct {char a, a_times, b, b_times, c, c_times;} second;
     struct {char a, a_times, b, c, plus;} third;
     struct {char a, b, c, d, d_times;} fourth;
     struct {char a, b, b_times, c;} fifth;
     struct {char a, a_times, b, plus;} sixth;
     struct {char a, b;} seventh;
     struct {char a, b, c;} eighth;
     struct {char x, y, z;} spare;           /* used nowhere */
};

struct activation activation = {
     {4, 4, 0, 1},
     {4, 7, 5, 6, 4, 5},
     {0, 0, 1, 5, 3},
     {0, 3, 2, 6, 3},
     {1, 7, 4, 0},
     {3, 4, 1, 2},
     {0, 2},
     {1, 2, 0},
     {6, 2, 0}
};
