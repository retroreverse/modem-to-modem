/* CHRMTM.C: Modem to Modem 1.0 for The Major BBS 6.x and Worldgroup (DOS), by Cheersoft.
 *
 * Two users ask for each other with a global command. From then on every character one of them sends goes
 * straight to the other's channel, so that modem games and file transfers run through the BBS.
 *
 * Rebuilt from CHRMTM.DLL. The names and comments are ours. Remarks that start with "Original:" mark
 * behaviour that looks like a mistake and is kept as it is. */
#include "gcomm.h"
#include "majorbbs.h"
#include "chrmtm.h"
#include "license.h"

#define INVOKE_SIZE      8         /* the command that calls the module        */
#define CODE_SIZE        10        /* an activation code, with room to spare   */
#define CTRL_X           24
#define CTRL_X_LIMIT     3         /* this many in a row end the session       */
#define WAKE_LIMIT       250       /* characters between two wake-up calls     */
#define FULL_LINE        255       /* longest input line outside a session     */
#define NOBODY           (-1)
#define LETTERS          26

#define FLAG_UNUSED      2         /* cleared at the start, never set or read  */

struct link {                      /* one for every channel                    */
     int flags;
     int partner;                  /*   channel asked for or connected, NOBODY */
     int old_state;                /*   where the user was before the session  */
     int old_substate;
     char ctrl_x_count;            /*   control-X characters in a row          */
     char wake_count;              /*   other characters since the last wake-up */
};

void EXPORT init__chrmtm(void);
int link_input(void);
void end_session(void);
int link_command(void);
char pass_character(int channel_number, int character);
int link_logon(void);
void link_shutdown(void);
void link_hangup(void);
int find_user(char *userid, int prefer_exact);
void make_activation_code(void);

struct module link_module = {
     "",                           /* the name comes from CHRMTM.MDF           */
     link_logon,
     link_input,
     dfsthn,
     NULL,
     NULL,
     link_hangup,
     NULL,
     NULL,
     link_shutdown
};

int module_number = 0;
char announce = 0;
char invoke_command[INVOKE_SIZE] = "";
char expected_code[CODE_SIZE] = "";
char entered_code[CODE_SIZE] = "";
struct link *link = NULL;          /* the current user's                       */
struct link *links = NULL;
FILE *messages = NULL;

void EXPORT init__chrmtm(void)
{
     stzcpy(link_module.descrp, gmdnam("CHRMTM.MDF"), MNMSIZ);
     module_number = register_module(&link_module);
     messages = opnmsg("chrmtm.mcv");
     links = (struct link *)alczer(nterms*sizeof(struct link));
     strcpy(invoke_command, stgopt(INVSTR));
     strcpy(entered_code, stgopt(ACTCOD));      /* Original: ACTCOD may be longer than entered_code */
     announce = ynopt(ANNOUNCE);
     make_activation_code();
     if (!sameas(expected_code, entered_code)) {
          if (today() >= dcdate("06/01/96")) {
               shocst("Cheersoft Modem to Modem Old Version", "You need to get a newer version!");
               shocst("Call 908-591-1234 voice for info", "Or 908-591-1171 to download it");
          }
          else {
               shocst("Cheersoft Modem To Modem Demo v1.0", "Cheersoft - 908-591-1234");
               globalcmd(link_command);
          }
     }
     else {
          shocst("Cheersoft Modem to Modem v1.0", "Thank you for registering!");
          globalcmd(link_command);
     }
     rstbtv();                     /* Original: no setbtv() went before; rstmbk() was probably meant */
}

/* A line of input in a session. pass_character() brings it about after three control-X or many characters. */
int link_input(void)
{
     link = &links[usrnum];
     if (link->ctrl_x_count >= CTRL_X_LIMIT) {
          end_session();
          return(0);
     }
     return(1);
}

/* Both users go back to where they were. */
void end_session(void)
{
     link = &links[usrnum];
     btuchi(usrnum, NULL);
     btuchi(link->partner, NULL);
     btucli(usrnum);
     btucli(link->partner);
     btumil(usrnum, FULL_LINE);
     btumil(link->partner, FULL_LINE);
     usrptr->flags &= ~NOGLOB;
     echon();
     usrptr->state = link->old_state;
     usrptr->substt = link->old_substate;
     usrptr->flags &= ~NOINJO;
     injacr();

     curusr(link->partner);
     link->partner = NOBODY;
     link = &links[usrnum];
     usrptr->flags &= ~NOGLOB;
     echon();
     usrptr->state = link->old_state;
     usrptr->substt = link->old_substate;
     usrptr->flags &= ~NOINJO;
     link->partner = NOBODY;
}

/* The global command: how to use it, ask for a session, or accept one. */
int link_command(void)
{
     int found;

     link = &links[usrnum];
     setmbk(messages);
     if (margc >= 1 && sameas(invoke_command, margv[0]) && hasmkey(TALKKEY)) {
          if (margc == 1) {
               prfmsg(CHTHOW, invoke_command, invoke_command);
               outprf(usrnum);
               return(-1);
          }
          rstrin();
          if ((found = find_user(margv[1], 1)) == 0) {
               prfmsg(USRNOT);
               outprf(usrnum);
               return(-1);
          }
          if (found != 1) {
               prfmsg(USRAMB);
               outprf(usrnum);
               return(-1);
          }
          if (othusp->flags&NOINJO) {
               prfmsg(USRBSY);
               outprf(usrnum);
               return(-1);
          }
          if (othusp->state == module_number) {
               prfmsg(USRCHT);
               outprf(usrnum);
               return(-1);
          }
          if (othusn == usrnum) {
               prfmsg(USRSLF);
               outprf(usrnum);
               return(-1);
          }
          if (links[othusn].partner == usrnum) {
               link->partner = othusn;
               link->flags &= ~FLAG_UNUSED;
               links[othusn].flags &= ~FLAG_UNUSED;
               btumil(othusn, 0);
               btumil(usrnum, 0);
               link->old_state = usrptr->state;
               links[othusn].old_state = othusp->state;
               link->old_substate = usrptr->substt;
               links[othusn].old_substate = othusp->substt;
               link->ctrl_x_count = 0;
               links[othusn].ctrl_x_count = 0;
               usrptr->state = module_number;
               usrptr->substt = 1;
               othusp->state = module_number;
               othusp->substt = 1;
               usrptr->flags |= NOGLOB;
               othusp->flags |= NOGLOB;
               usrptr->flags |= NOINJO;
               othusp->flags |= NOINJO;
               btucli(othusn);
               btuclo(othusn);
               btuchi(othusn, pass_character);
               btuclo(usrnum);
               btucli(usrnum);
               btuchi(usrnum, pass_character);
               prfmsg(ENTCHT);
               outprf(usrnum);
               outprf(othusn);
               return(0);          /* Original: the BBS is told that the command was not for this module */
          }
          else if (!hasmkey(TALKKEY)) {           /* Original: never so, the key was checked above */
               prfmsg(NOACCS);
               outprf(usrnum);
               return(-1);
          }
          else {
               prfmsg(RQSTCH, usaptr->userid, invoke_command, usaptr->userid, usaptr->sex == 'M' ? "him" : "her");
               if (injoth()) {
                    link->partner = othusn;
                    prfmsg(RQSTOK, othuap->userid);
               }
               else {
                    prfmsg(RQSTNO, othuap->userid);
               }
          }
          outprf(usrnum);
          return(-1);
     }
     return(0);
}

/* Called by the channel driver for every character received in a session. The input status that is put in
 * makes the BBS call link_input(), which ends the session or only shows that the user is still active. */
char pass_character(int channel_number, int character)
{
     int partner;

     link = &links[channel_number];
     partner = link->partner;
     if (character == CTRL_X) {
          link->ctrl_x_count++;
     }
     else {
          link->ctrl_x_count = 0;
          link->wake_count++;
     }
     if (link->ctrl_x_count >= CTRL_X_LIMIT) {
          chiinj(channel_number, CRSTG);
     }
     if (link->wake_count >= WAKE_LIMIT) {
          chiinj(channel_number, CRSTG);
          link->wake_count = 0;
     }
     chiout(partner, character);
     return(0);
}

int link_logon(void)
{
     setmbk(messages);
     link = &links[usrnum];
     link->partner = NOBODY;
     if (announce) {
          prfmsg(MTMANN);
          outprf(usrnum);
     }
     rstmbk();
     return(0);
}

void link_shutdown(void)
{
     clsmsg(messages);
}

/* Original: a user who asked for nobody has partner -1, and user[-1] is read. */
void link_hangup(void)
{
     link = &links[usrnum];
     if (user[link->partner].state == module_number && usrptr->state == module_number) {
          curusr(link->partner);
          end_session();
          injacr();
     }
}

/* Finds an online user by the beginning of the User-ID and sets othusn, othusp and othuap.
 * Returns the number of users that fit; 1 as soon as one fits exactly and prefer_exact is set. */
int find_user(char *userid, int prefer_exact)
{
     int count, last;

     count = 0;
     for (othusn = 0, othusp = user; othusn < nterms; othusn++, othusp++) {
          othuap = uacoff(othusn);
          if (!(othusp->flags&INVISB) && othusp->class >= SUPLON && sameto(userid, othuap->userid)) {
               if (prefer_exact && sameas(userid, othuap->userid)) {
                    return(1);
               }
               last = othusn;
               count++;
          }
     }
     if (count == 1) {
          othusn = last;
          othusp = &user[othusn];
          othuap = uacoff(othusn);
     }
     return(count);
}

#define DIGIT(place)     bturno[activation.place]
#define LETTER(sum)      ((sum)%LETTERS+'A')

/* The activation code that belongs to this BBS's registration number. The constants are in LICENSE.H. */
void make_activation_code(void)
{
     char code[9];

     code[0] = LETTER(DIGIT(first.a)*DIGIT(first.b)*activation.first.times+DIGIT(first.c));
     code[1] = LETTER(DIGIT(second.a)*activation.second.a_times+DIGIT(second.b)*activation.second.b_times
                      +DIGIT(second.c)*activation.second.c_times);
     code[2] = LETTER(DIGIT(third.a)*activation.third.a_times+DIGIT(third.b)*DIGIT(third.c)
                      +activation.third.plus);
     code[3] = LETTER(DIGIT(fourth.a)+DIGIT(fourth.b)+DIGIT(fourth.c)+DIGIT(fourth.d)*activation.fourth.d_times);
     code[4] = LETTER(DIGIT(fifth.a)+DIGIT(fifth.b)*activation.fifth.b_times+DIGIT(fifth.c));
     code[5] = LETTER(DIGIT(sixth.a)*activation.sixth.a_times+DIGIT(sixth.b)+activation.sixth.plus);
     code[6] = LETTER(DIGIT(seventh.a)*DIGIT(seventh.b));
     code[7] = LETTER(DIGIT(eighth.a)+DIGIT(eighth.b)*DIGIT(eighth.c));
     code[8] = '\0';
     strcpy(expected_code, code);
}
