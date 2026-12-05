/* A uinput device named like the SHIELD's CEC pad: vpad <cmd>...
 * cmds: hold N (ms sleep), center, back, up, down, left, right. Keeps the device alive for the whole run. */
#include <fcntl.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static int fd;
static void emit(int type, int code, int val)
{ struct input_event ie; memset(&ie, 0, sizeof(ie)); ie.type = type; ie.code = code; ie.value = val; write(fd, &ie, sizeof(ie)); }
static void tap(int code)
{ emit(EV_KEY, code, 1); emit(EV_SYN, SYN_REPORT, 0); usleep(80000); emit(EV_KEY, code, 0); emit(EV_SYN, SYN_REPORT, 0); usleep(250000); }
int main(int argc, char **argv)
{
   struct uinput_setup us; int i;
   int keys[] = { KEY_SELECT, KEY_BACK, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, BTN_A, BTN_B, BTN_START };
   fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
   if (fd < 0) { perror("uinput"); return 1; }
   ioctl(fd, UI_SET_EVBIT, EV_KEY);
   for (i = 0; i < (int)(sizeof(keys)/sizeof(keys[0])); i++) ioctl(fd, UI_SET_KEYBIT, keys[i]);
   memset(&us, 0, sizeof(us));
   us.id.bustype = BUS_VIRTUAL; us.id.vendor = 0x0955; us.id.product = 0x7214;
   strcpy(us.name, "SHIELD Virtual Controller");
   ioctl(fd, UI_DEV_SETUP, &us); ioctl(fd, UI_DEV_CREATE);
   if (argc > 2 && !strcmp(argv[1], "follow"))
   {
      /* follow <file>: run each line appended to the file; "quit" ends */
      FILE *f = fopen(argv[2], "r"); char line[64];
      if (!f) { perror("follow"); return 1; }
      for (;;)
      {
         if (!fgets(line, sizeof(line), f)) { clearerr(f); usleep(50000); continue; }
         line[strcspn(line, "\r\n")] = 0;
         if (!strcmp(line, "quit")) break;
         if (!strcmp(line, "center")) tap(KEY_SELECT);
         else if (!strcmp(line, "back")) tap(KEY_BACK);
         else if (!strcmp(line, "up")) tap(KEY_UP);
         else if (!strcmp(line, "down")) tap(KEY_DOWN);
         else if (!strcmp(line, "left")) tap(KEY_LEFT);
         else if (!strcmp(line, "right")) tap(KEY_RIGHT);
      }
      fclose(f); ioctl(fd, UI_DEV_DESTROY); close(fd); return 0;
   }
   for (i = 1; i < argc; i++)
   {
      if (!strcmp(argv[i], "hold") && i + 1 < argc) { usleep(atoi(argv[++i]) * 1000); continue; }
      if (!strcmp(argv[i], "center")) tap(KEY_SELECT);
      else if (!strcmp(argv[i], "back")) tap(KEY_BACK);
      else if (!strcmp(argv[i], "up")) tap(KEY_UP);
      else if (!strcmp(argv[i], "down")) tap(KEY_DOWN);
      else if (!strcmp(argv[i], "left")) tap(KEY_LEFT);
      else if (!strcmp(argv[i], "right")) tap(KEY_RIGHT);
      printf("%s\n", argv[i]); fflush(stdout);
   }
   ioctl(fd, UI_DEV_DESTROY); close(fd); return 0;
}
