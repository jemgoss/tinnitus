/** @file tone.c
 */

#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <signal.h>
#ifndef WIN32
#include <unistd.h>
#endif
#include <jack/jack.h>

jack_port_t *output_port;
jack_client_t *client;

#ifndef M_PI
#define M_PI  (3.14159265)
#endif

#define CLIENT_NAME "tone"
#define DEFAULT_PHASE_INC 10
#define DEFAULT_SCALE 0.2

#define TABLE_SIZE   (1000)
typedef struct
{
	jack_default_audio_sample_t sine[TABLE_SIZE];
	int phase;
	int phase_inc;
}
paTestData;

static void signal_handler(int sig)
{
	jack_client_close(client);
	fprintf(stderr, "signal received, exiting ...\n");
	exit(0);
}

/**
 * The process callback for this JACK application is called in a
 * special realtime thread once for each audio cycle.
 *
 * This client follows a simple rule: when the JACK transport is
 * running, write nframes sine wave samples to the two outputs ports.
 * When it stops, exit.
 */

int
process(jack_nframes_t nframes, void *arg)
{
	jack_default_audio_sample_t *out;
	paTestData *data = (paTestData*)arg;

	out = (jack_default_audio_sample_t*) jack_port_get_buffer(output_port, nframes);

	for (int i = 0; i < nframes; i++) {
		out[i] = data->sine[data->phase];
		data->phase += data->phase_inc;
		if (data->phase >= TABLE_SIZE)
			data->phase -= TABLE_SIZE;
	}
    
	return 0;      
}

/**
 * JACK calls this shutdown_callback if the server ever shuts down or
 * decides to disconnect the client.
 */
void
jack_shutdown(void *arg)
{
	exit(1);
}

int
main(int argc, char *argv[])
{
	const char **ports;
	jack_status_t status;
	paTestData data;
	int phase_inc = DEFAULT_PHASE_INC;
	float scale = DEFAULT_SCALE;

	if (argc >= 2) {
		phase_inc = atoi(argv[1]);
	}
	if (argc >= 3) {
		scale = atof(argv[2]);
	}

	for (int i = 0; i < TABLE_SIZE; i++) {
		data.sine[i] = scale * (float) sin(((double)i/(double)TABLE_SIZE) * 2 * M_PI);
	}
	data.phase = 0;
	data.phase_inc = phase_inc;
  
	/* open a client connection to the JACK server */

	client = jack_client_open(CLIENT_NAME, JackNoStartServer, &status);
	if (client == NULL) {
		fprintf (stderr, "JACK server not running?\n");
		exit(1);
	}

	/* tell the JACK server to call `process()' whenever
	   there is work to be done.
	*/

	jack_set_process_callback(client, process, &data);

	/* tell the JACK server to call `jack_shutdown()' if
	   it ever shuts down, either entirely, or if it
	   just decides to stop calling us.
	*/

	jack_on_shutdown(client, jack_shutdown, 0);

	/* create one port */
	output_port = jack_port_register(client, "output", JACK_DEFAULT_AUDIO_TYPE, JackPortIsOutput, 0);

	if (output_port == NULL) {
		fprintf(stderr, "no more JACK ports available\n");
		exit(1);
	}

	/* Tell the JACK server that we are ready to roll.  Our
	 * process() callback will start running now. */

	if (jack_activate(client)) {
		fprintf(stderr, "cannot activate client");
		exit(1);
	}

	/* Connect the ports.  You can't do this before the client is
	 * activated, because we can't make connections to clients
	 * that aren't running.  Note the confusing (but necessary)
	 * orientation of the driver backend ports: playback ports are
	 * "input" to the backend, and capture ports are "output" from
	 * it.
	 */
 	
	ports = jack_get_ports(client, NULL, NULL, JackPortIsPhysical | JackPortIsInput);
	if (ports == NULL) {
		fprintf(stderr, "no physical playback ports\n");
		exit(1);
	}

	for (int i = 0; ports[i]; i++) {
		if (jack_connect(client, jack_port_name(output_port), ports[i])) {
			fprintf(stderr, "cannot connect output ports\n");
		}
	}

	jack_free(ports);
    
    /* install a signal handler to properly quit jack client */
#ifdef WIN32
	signal(SIGINT, signal_handler);
	signal(SIGABRT, signal_handler);
	signal(SIGTERM, signal_handler);
#else
	signal(SIGQUIT, signal_handler);
	signal(SIGTERM, signal_handler);
	signal(SIGHUP, signal_handler);
	signal(SIGINT, signal_handler);
#endif

	/* keep running until the Ctrl+C */

	while (1) {
	#ifdef WIN32 
		Sleep(1000);
	#else
		sleep(1);
	#endif
	}

	jack_client_close(client);
	exit(0);
}
