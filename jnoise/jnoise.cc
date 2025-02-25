/*
    Copyright (C) 2003-2010 Fons Adriaensen <fons@kokkinizita.net>
    
    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
*/


// --------------------------------------------------------------------------------


#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>
#include <cstring>
#include <jack/jack.h>
#include "rngen.h"

static jack_client_t  *client;
static jack_port_t    *jack_out_white;
static jack_port_t    *jack_out_pink;
static Rngen          rngen;
static float          b0, b1, b2, b3, b4, b5, b6;
static float          gain = 1.0f;

static void jack_shutdown (void *arg)
{
    exit (1);
}

#define NOISE_TYPE_WHITE 1
#define NOISE_TYPE_PINK 2

static int process(jack_nframes_t nframes, void *arg)
{
    jack_default_audio_sample_t *op1, *op2;
    if (jack_out_white) {
        op1 = (jack_default_audio_sample_t*) jack_port_get_buffer(jack_out_white, nframes);
    }
    else op1 = NULL;
    if (jack_out_pink) {
        op2 = (jack_default_audio_sample_t*) jack_port_get_buffer(jack_out_pink, nframes);
    }
    else op2 = NULL;

    jack_default_audio_sample_t x;

    while (nframes--) {
    	x = gain * rngen.grandf();
        if (jack_out_white) {
    	    *op1++ = 0.07071f * x;
        }
        if (jack_out_pink) {
            x *= 0.023f;
            b0 = 0.99886f * b0 + 0.0555179f * x;
            b1 = 0.99332f * b1 + 0.0750759f * x;
            b2 = 0.96900f * b2 + 0.1538520f * x;
            b3 = 0.86650f * b3 + 0.3104856f * x;
            b4 = 0.55000f * b4 + 0.5329522f * x;
            b5 = -0.7616f * b5 - 0.0168980f * x;
            *op2++ = b0 + b1 + b2 + b3 + b4 + b5 + b6 + x * 0.5362f;
            b6 = x * 0.115926f;
        }
    }

    return 0;
}

int main(int argc, char *argv[])
{
    jack_options_t  opts;
    jack_status_t   status;
    int noise_type = NOISE_TYPE_WHITE | NOISE_TYPE_PINK;

    if (argc >= 2) {
        if (strcmp(argv[1], "white") == 0) {
            noise_type = NOISE_TYPE_WHITE;
        } else if (strcmp(argv[1], "pink") == 0) {
            noise_type = NOISE_TYPE_PINK;
        } else if (strcmp(argv[1], "both") == 0) {
            noise_type = NOISE_TYPE_WHITE | NOISE_TYPE_PINK;
        } else {
            fprintf(stderr, "Unknown noise type '%s': only 'white', 'pink' or 'both' are accepted\n", argv[1]);
	        return 1;
        }
    }
    if (argc >= 3) {
        float g = atof(argv[2]);
        if (g > -10) {
    	    fprintf(stderr, "Level is too high, max = -10dB\n");
	        return 1;
        }
        gain = powf(10.0f, 0.05f * (g + 20));
    }
    
    opts = JackNoStartServer;
    if ((client = jack_client_open("jnoise", opts, &status)) == 0) {
        fprintf(stderr, "Can't connect to JACK\n");
        return 1;
    }

    jack_set_process_callback(client, process, 0);
    jack_on_shutdown(client, jack_shutdown, 0);
    if (noise_type & NOISE_TYPE_WHITE) {
        jack_out_white = jack_port_register(client, "white", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);
    }
    if (noise_type & NOISE_TYPE_PINK) {
        jack_out_pink = jack_port_register(client, "pink",  JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);
    }

    rngen.init(0);

    if (jack_activate(client)) {
        fprintf(stderr, "Can't activate JACK");
        return 1;
    }

    /* Connect the ports.  You can't do this before the client is
	 * activated, because we can't make connections to clients
	 * that aren't running.  Note the confusing (but necessary)
	 * orientation of the driver backend ports: playback ports are
	 * "input" to the backend, and capture ports are "output" from
	 * it.
	 */
 	
    const char **ports = jack_get_ports(client, NULL, NULL, JackPortIsPhysical | JackPortIsInput);
	if (ports == NULL) {
		fprintf(stderr, "no physical playback ports\n");
		exit(1);
	}

	for (int i = 0; ports[i]; i++) {
        if (jack_out_white) {
            if (jack_connect(client, jack_port_name(jack_out_white), ports[i])) {
                fprintf(stderr, "cannot connect output ports\n");
            }
        }
        if (jack_out_pink) {
            if (jack_connect(client, jack_port_name(jack_out_pink), ports[i])) {
                fprintf(stderr, "cannot connect output ports\n");
            }
        }
	}

	jack_free(ports);

    while (1) {
        usleep(200000);
    }
    return 0;
}
