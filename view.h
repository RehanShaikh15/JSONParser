#ifndef VIEW_H
#define VIEW_H

char* view_get_input(void);                // reads a line (heap) or returns NULL on EOF
void view_show(const char *title, const char *content);
void view_show_error(const char *msg);

#endif
