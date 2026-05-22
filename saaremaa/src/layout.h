#ifndef LAYOUT_H
#define LAYOUT_H

struct saaremaa_server;

void layout_arrange(struct saaremaa_server *server);
void layout_arrange_workspace(struct saaremaa_server *server, int ws_num);
void layout_toggle(struct saaremaa_server *server);

#endif
