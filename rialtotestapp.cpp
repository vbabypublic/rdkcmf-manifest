#include <gst/gst.h>
#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <csignal>  // Include for signal handling

using namespace std;

static GMainLoop *loop;
static GstElement *pipeline;
static GstState current_state = GST_STATE_NULL;

// Function prototype for signal_handler
void signal_handler(int signum);

// Function to handle user input
void handle_input() {
    cout << "Enter command (play/pause/stop/seek/printpos/rate/quit): ";
    string input;
    getline(cin, input);

    if (input == "play") {
        if (current_state != GST_STATE_PLAYING) {
            gst_element_set_state(pipeline, GST_STATE_PLAYING);
            current_state = GST_STATE_PLAYING;
        }
    } else if (input == "pause") {
        if (current_state == GST_STATE_PLAYING) {
            gst_element_set_state(pipeline, GST_STATE_PAUSED);
            current_state = GST_STATE_PAUSED;
        }
    } else if (input == "stop") {
        if (current_state != GST_STATE_NULL) {
            gst_element_set_state(pipeline, GST_STATE_NULL);
            current_state = GST_STATE_NULL;
        }
    } /*else if (input == "seek") {
        cout << "Enter position to seek (in seconds): ";
        string position_str;
        getline(cin, position_str);
        gint64 position = gint64(stof(position_str) * GST_SECOND);
  guint rate = 1;
        //     gst_element_seek_simple(pipeline, GST_FORMAT_TIME, static_cast<GstSeekFlags>(GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_ACCURATE), position);
    gst_element_seek(pipeline, rate, GST_FORMAT_TIME, GST_SEEK_FLAG_ACCURATE, GST_SEEK_TYPE_SET, position, GST_SEEK_TYPE_NONE, GST_CLOCK_TIME_NONE);

    } */
else if (input == "seek") {
        cout << "Enter seek position (in seconds): ";
        string seek_position_str;
        getline(cin, seek_position_str);
        gint64 seek_position = static_cast<gint64>(stof(seek_position_str) * GST_SECOND);

        if (current_state != GST_STATE_NULL) {
            GstEvent *seek_event = gst_event_new_seek(1.0, GST_FORMAT_TIME, GST_SEEK_FLAG_FLUSH,
                                                      GST_SEEK_TYPE_SET, seek_position, GST_SEEK_TYPE_NONE, GST_CLOCK_TIME_NONE);
            if (gst_element_send_event(pipeline, seek_event)) {
                cout << "Seeking to position: " << seek_position_str << " seconds.\n";
            } else {
                cout << "Seeking failed. Make sure the pipeline is in the playing or paused state.\n";
            }
        }
    }


    else if (input == "printpos") {
        GstFormat format = GST_FORMAT_TIME;
        gint64 current_pos, duration;
        if (gst_element_query_position(pipeline, format, &current_pos) &&
            gst_element_query_duration(pipeline, format, &duration)) {
            cout << "Current position: " << fixed << setprecision(2) << double(current_pos) / GST_SECOND
                 << " seconds out of " << double(duration) / GST_SECOND << " seconds." << endl;
        } else {
            cout << "Failed to query position or duration." << endl;
        }
    } else if (input == "rate") {
        cout << "Enter playback rate (e.g., 1.0 for normal speed): ";
        string rate_str;
        getline(cin, rate_str);
        gdouble rate = gdouble(stof(rate_str));
        gst_element_set_state(pipeline, GST_STATE_PAUSED);
        gst_element_set_state(pipeline, GST_STATE_PLAYING);
        gst_element_set_state(pipeline, GST_STATE_PAUSED);
        gst_element_seek(pipeline, rate, GST_FORMAT_TIME, static_cast<GstSeekFlags>(GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_ACCURATE),
                         GST_SEEK_TYPE_SET, 0, GST_SEEK_TYPE_NONE, GST_CLOCK_TIME_NONE);
        gst_element_set_state(pipeline, GST_STATE_PLAYING);
    } else if (input == "quit") {
        g_main_loop_quit(loop);
    } else {
        cout << "Invalid command. Try again." << endl;
    }
}

// Function to handle bus messages
gboolean bus_callback(GstBus *bus, GstMessage *msg, gpointer data) {
    switch (GST_MESSAGE_TYPE(msg)) {
        case GST_MESSAGE_ERROR: {
            GError *err;
            gchar *debug_info;
            gst_message_parse_error(msg, &err, &debug_info);
            g_printerr("Error received from element %s: %s\n", GST_OBJECT_NAME(msg->src), err->message);
            g_printerr("Debugging information: %s\n", debug_info ? debug_info : "none");
            g_error_free(err);
            g_free(debug_info);
            g_main_loop_quit(loop);
            break;
        }
        case GST_MESSAGE_EOS:
            g_print("End-Of-Stream reached.\n");
            g_main_loop_quit(loop);
            break;
        default:
            break;
    }
    return TRUE;
}
void signal_handler(int signum) {
    std::cout << "Signal received: " << signum << std::endl;

    // Cleanup before exiting
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    g_main_loop_unref(loop);

    // Terminate the program
    exit(signum);
}
int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    std::string url = "http://commondatastorage.googleapis.com/gtv-videos-bucket/sample/BigBuckBunny.mp4";

    const std::string& pipeline_str = "souphttpsrc location=" + url + " ! qtdemux name=demux demux.audio_0 ! rialtomseaudiosink demux.video_0 ! rialtomsevideosink";

    pipeline = gst_parse_launch(pipeline_str.c_str(), NULL);

    if (!pipeline) {
        g_printerr("Failed to create pipeline.\n");
        return -1;
    }

    GstBus *bus = gst_element_get_bus(pipeline);
    gst_bus_add_watch(bus, (GstBusFunc)bus_callback, NULL);
    gst_object_unref(bus);

    loop = g_main_loop_new(NULL, FALSE);

    // Set up the signal handler for Ctrl+C
    signal(SIGINT, signal_handler);

    g_print("Simple GStreamer Player\n");

    while (true) {
        handle_input();
        g_main_context_iteration(NULL, FALSE);
    }

    // Cleanup before exiting
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    g_main_loop_unref(loop);

    return 0;
}


