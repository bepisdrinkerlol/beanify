
/*
  disclaimer: this project used AI.... in manners like the following:
    -there was a segfault or something in my program and i used chatgpt to debug it (happened MANY times didnt EXCLUSIVELY use ai though)
    -i used chatgpt to figure out how to layout a certain window or fix several other gtk widget errors
    -i used chatgpt for ideas on how to approach a certain thing i wanted to do like the layout on a window
    -used chatgpt to debug other gtk / curl related bugs aswell
    -used chatgpt to explain how certain inner-workings of gtk / curl / gstreamer / etc work
    -used chatgpt to suggest certain better methods of handling youtube searching 
    (was using official youtube API but now i do it with yt-dlp also most of the incorporation of this was done by me, chatgpt suggested to add --flat-playlist to the yt-dlp command to make it faster)

  prior to this project i did/made the following:
  completed cs50x 2024 (took ~two years cause of irl stuff + no certificate since i took so long + didnt submit final project)
  ~2 ugly websites with html/css/js (no frameworks)
  a terminal subsitution cipher program like the cs50 problem, only with a key generator option and an unenciphering option (also txt file support)
  a subsitution cipher program like the cs50 problem, like the above but with a GUI made in GTK4 (very minimal and simple looking)

  so pretty much this is my first big project in C so keep that in mind

  not all of the suggestions from chatgpt were marked, i forgot alot of them or something like that
  the curl-downloading functions were pretty much copy-pasted from AI/curl docs examples and modified slightly by me
  on lines 645 and 646 and 660 and 661 the GTK_WIDGET_SET_HALIGN and GTK_WIDGET_SET_VALIGN values were things i added after asking AI
  why they taking up more space than necessary or something like that maybe i think
  
  this project was made by extending the functionality in this tutorial code : https://gstreamer.freedesktop.org/documentation/tutorials/basic/toolkit-integration.html?gi-language=c

  update: its been a month and a half or so, im using chatgpt a LOT more, mostyl to suggest approaches / review windows compatibility
  the filtering downloads function was all coded by chatgpt it does work though and idk how much docs i would have had to read to be able to understand what the docs meant about flowboxes wrap their children in some container
  also i didnt even know flowboxes had their own built-in filter functionality setting

  TLDR: reading docs is hard, i used AI
*/

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define popen _popen
#define pclose _pclose
#define mkdir(path, mode) _mkdir(path)
#define access _access
#define F_OK 0
#else
#include <unistd.h>
#endif

#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include "helpers.h"

/*#include <libintl.h>
#define _(String) gettext(String) < -- dont really remember why this was here or something like that maybe
*/

#include <gtk/gtk.h>
#include <gst/gst.h>
#include <gdk/gdk.h>
#include <curl/curl.h>
#include "cJSON.h"

bool already_searching = false;
bool already_downloading = false;
bool first_search = true;
bool fullscreen = false;

CURLcode result;

int imgcounter = 0;
int actual_results = 0;
GtkWidget *loading_spinner;
const int max_filename_length = 40;
GtkWidget *progress_label, *progress_bar_content_area, *progress_info_bar;
GdkPixbuf *beanify_pixbuf;
GtkWidget *beanify_image;

GtkWidget *temp_window;
GtkWidget *set_location_dialog;

/*general notes:  

  - todo: make a build without yt-dlp to showcase in coding servers 


  - review the code once again, and understand everything more deeply, modify comments etc (after chatgpt added a function).

  - add keyboard shortcuts for stuff (fullscreen, switch windows, search, etc)
  - add functionality to delete videos aswell(probably pretty easy)
  - fix the download_data json so that when a video is deleted the entry also gets deleted

  - the load_playlists function is very confusing with all the string manipulation, i probably have to fix that somehow

  - seems there is serious bug/s in the seeking functionality / gstreamer pipeline (this turned out to be incorrect video formats or something like that)

  - add "caption feature" (videos have option to show captions / lyrics)
    -sub notes:
    this would be pretty hard to do probably but i'll figure it out later

  - according to chatgpt my architecture is ass or something like that (but we shall see or something like that)

  - progress bar has been added (sort of), json extraction function has been fixed to not allow null-derefing(hopefully), filename/uri handling has been improved, and yt-dlp finally is ran using popen() instead of system()
  (now i've gotta utilize the popen stuff to check for more potential errors)
  eg: video didnt complete it's download or yt-dlp is asking for cookies etc
    
  - once the program layout is satisfactory i have to really clean up the whole code of this program and make it compatible with windows etc.
*/

/* Structure to contain all our information, so we can pass it around */
typedef struct _CustomData {
  GstElement *playbin;           /* Our one and only pipeline */

  GtkWidget *sink_widget;         /* The widget where our video will be displayed */
  GtkWidget *slider;              /* Slider widget to keep track of current position */    
  gulong slider_update_signal_id; /* Signal ID for the slider update signal */

  GstState state;                 /* Current state of the pipeline */
  gint64 duration;                /* Duration of the clip, in nanoseconds */

  GtkWidget *folder_dialog; // folder dialog for choosing / importing files 

  GtkWidget *main_content;
  GtkWidget *mainWindow;
  GtkWidget *controls;
  GtkWidget *menu_hbox;
  GSList *playlist;
  GtkWidget *toggle_play_button;
  GtkWidget *toggle_play_image;
  int current_song;
  int list_size;

  // playlist window widgets / variables
  GtkWidget *playlistScrollWindow;
  GtkWidget *playlistMainHbox;
	GtkWidget *playlistResultsFlowBox;
  GtkWidget *playlist_search_entry;
  GdkPixbuf *download_list_pixbufs[max_download_results];
	GtkWidget *download_list_thumbnails[max_download_results];
	GtkWidget *download_list_buttons[max_download_results];
  GtkWidget *download_list_hboxes[max_download_results];
  GtkWidget *download_list_label_vboxes[max_download_results];
  GtkWidget *download_list_title_labels[max_download_results];
  GtkWidget *download_list_duration_labels[max_download_results];
  GtkWidget *historyListFlowBox;
  GtkWidget *history_list_buttons[max_history_results];
  GtkWidget *history_list_hboxes[max_history_results];
  GtkWidget *history_list_vboxes[max_history_results];
  GdkPixbuf *history_list_pixbufs[max_history_results];
  GtkWidget *history_list_thumbnails[max_history_results];
  GtkWidget *history_list_title_labels[max_history_results];
  GtkWidget *history_list_duration_labels[max_history_results];
  GtkWidget *playlist_current_window;

  // search window widgets / variables
  GtkWidget *swScrollWindow;
  GtkWidget *swMainVbox;
  GtkWidget *swResultsBox;
  GtkWidget *swButtonHboxes[max_results];
  GtkWidget *swVboxes[max_results];
  GtkWidget *download_video_buttons[max_results];
  GtkWidget *download_mp3_buttons[max_results];
  GtkWidget *search_thumbnails[max_results];
  GtkWidget *search_titles[max_results];
  GtkWidget *playlistMenuVbox;
  char *titles[max_results];
  char *video_urls[max_results];
  char *search_query;

  // some other stuff
  int result_id[max_results];
  char *json_filename;
  cJSON *json_data;
  gint64 last_seek_time;
  GtkWidget *current_window;
  int download_count;

} CustomData;

CustomData *global_data;

static void toggle_folder (GtkWidget *button, GtkPopover* popover);
static void play_cb (GtkButton *button, CustomData *data);
static void pause_cb (GtkButton *button, CustomData *data);
static void stop_cb (GtkButton *button, CustomData *data);
static void delete_event_cb (GtkWidget *widget, GdkEvent *event, CustomData *data);
static void slider_cb (GtkRange *range, CustomData *data);
static void process_files(GtkWidget *button, CustomData *data);
static void create_ui (CustomData *data);
static gboolean refresh_ui (CustomData *data);
static void error_cb (GstBus *bus, GstMessage *msg, CustomData *data);
static void eos_cb (GstBus *bus, GstMessage *msg, CustomData *data);
static void state_changed_cb (GstBus *bus, GstMessage *msg, CustomData *data);
static void application_cb (GstBus *bus, GstMessage *msg, CustomData *data);
static void switch_windows(
  GtkButton* self,
  CustomData *data
);
void seek_previous(GtkWidget *button, CustomData *data);
void seek_next(GtkWidget *button, CustomData *data);
void
change_volume (
  GtkScaleButton* self,
  gdouble value,
  CustomData *data
);
void
submit_search (
  GtkEntry* self,
  gpointer user_data
);
static void show_search_window (GtkButton *button, CustomData *data);
void update_playbin(CustomData *data);
static size_t write_cb(void *ptr, size_t size, size_t nmemb, void *stream);
void get_json(const char *query, char *json_filename, CustomData *data);
char *set_image_name(CustomData *data);
void *show_search(void *data_pointer);
gboolean load_sw_widgets(gpointer data_pointer);
void *download_video(void *data_pointer);
bool extract_from_json(cJSON *json);
void
video_click_callback (
  GtkButton* self,
  gpointer user_data
);
void free_search_data(void *user_data);
void *get_json_thread_function(void *data_pointer);
void *submit_search_thread_function(void *data_pointer);
static void duration_changed_cb (GstBus *bus, GstMessage *msg, CustomData *data);
void download_mp3_callback(GtkButton *self, gpointer user_data);
void *download_mp3(void *data_pointer);
void show_playlists(GtkButton *self, gpointer user_data);
void show_settings(GtkButton *self, gpointer user_data);
void set_save_location(GtkButton *self, CustomData *data);
static void enforce_save_location(CustomData *data);
void load_playlist_widgets(CustomData *data);
void play_downloaded_video(GtkButton *self, void *user_data);
void free_playlist_data(void *user_data);
void free_history_data(CustomData *data);
gboolean stop_spinner_idle(void *data_pointer);
void initialize_app_folders(void);
gboolean update_progress_label(gpointer user_data);
gboolean hide_progress_bar_idle(void *data_pointer);
void filter_downloads(GtkEntry *entry, gpointer user_data);
gboolean flowbox_filter_func(GtkFlowBoxChild *child, gpointer user_data);

int main(int argc, char *argv[]) {


  // initialzing curl, checking result
  result = curl_global_init(CURL_GLOBAL_ALL);

  if(result) 
  {
    fprintf(stderr, "Could not init curl\n");
    return (int)result;
  }

  CustomData data; // this is the main data struct in the program(contains many widgets)
  
  // initializing required variables
  GstStateChangeReturn ret;
  GstBus *bus;
  GstElement *gtkglsink, *videosink;

  /* Initialize GTK */
  gtk_init (&argc, &argv);

  /* Initialize GStreamer */
  gst_init (&argc, &argv);

  /* initializing stuff*/
  memset (&data, 0, sizeof (data));
  memset (&search_data, 0, sizeof(youtube_search_data_struct));
  data.duration = GST_CLOCK_TIME_NONE;
  data.current_song = 0;
  data.list_size = 0;
  data.last_seek_time = 0;

  global_data = &data; // getting a global pointer to data

  // variables for the first-time startup setting program folder location 
  temp_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  set_location_dialog = gtk_file_chooser_dialog_new("Set location", GTK_WINDOW(temp_window), GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER, "_Cancel", GTK_RESPONSE_CANCEL, "Set folder", GTK_RESPONSE_ACCEPT, NULL);

  // getting user's "home" location (~ on linux)
  #ifdef _WIN32
  const char *home = getenv("APPDATA");
  #else
  const char *home = getenv("HOME");
  #endif

  if(!home)
  {
    printf("couldnt get envvar HOME on linux or APPDATA on windows \n");
    return 1;
  }

  // making a spotify_clone folder in users .config to store main data (like the user's selected save location)
  char *beanify_folder_path;
  #ifdef _WIN32
  beanify_folder_path = g_build_filename(home, "spotify_clone", NULL);
  #else
  beanify_folder_path = g_build_filename(home, ".config/spotify_clone", NULL);
  #endif
  
  mkdir(beanify_folder_path, 0777);

  free(beanify_folder_path);

  // setting global config_path string
  #ifdef _WIN32
  config_path = g_build_filename(home, "spotify_clone", "program_data.json", NULL);
  #else
  config_path = g_build_filename(home, ".config", "spotify_clone", "program_data.json", NULL);
  #endif

  if (access(config_path, F_OK) == 0)
  {
    // if the config file is there, reading the contents (which should be the save location) into global save_location
    FILE *fptr = fopen(config_path, "r");
    fseek(fptr, 0, SEEK_END);
    int save_location_length = ftell(fptr);
    rewind(fptr);
    save_location = malloc((sizeof(char) * save_location_length) + 1);
    fread(save_location, 1, save_location_length, fptr);
    save_location[save_location_length] = '\0';
    fclose(fptr);
  }
  else
  {
    // if no config file, then forcing user to select a folder to save program files in before continuing
    enforce_save_location(&data);  // this should set the save_location global variable
    initialize_app_folders();
  }


  /* Create the elements */
  data.playbin = gst_element_factory_make ("playbin", "playbin");
  videosink = gst_element_factory_make ("glsinkbin", "glsinkbin");
  gtkglsink = gst_element_factory_make ("gtkglsink", "gtkglsink");

  /* Here we create the GTK Sink element which will provide us with a GTK widget where
   * GStreamer will render the video at and we can add to our UI.
   * Try to create the OpenGL version of the video sink, and fallback if that fails */
  if (gtkglsink != NULL && videosink != NULL) {
    g_printerr ("Successfully created GTK GL Sink");

    g_object_set (videosink, "sink", gtkglsink, NULL);

    /* The gtkglsink creates the gtk widget for us. This is accessible through a property.
     * So we get it and use it later to add it to our gui. */
    g_object_get (gtkglsink, "widget", &data.sink_widget, NULL);
  } else {
    g_printerr ("Could not create gtkglsink, falling back to gtksink.\n");

    videosink = gst_element_factory_make ("gtksink", "gtksink");
    g_object_get (videosink, "widget", &data.sink_widget, NULL);
  }

  if (!data.playbin || !videosink) {
    g_printerr ("Not all elements could be created.\n");
    return -1;
  }

  char *test_video_path = g_build_filename("file:///", save_location, "idiots_of_gmod.webm", NULL);

  /* Set the URI to play */
  g_object_set (data.playbin, "uri", test_video_path, NULL);

  free(test_video_path);
  
  /* Set the video-sink  */
  g_object_set (data.playbin, "video-sink", videosink, NULL);

  g_object_set(data.playbin, "volume", 0.05, NULL);

  /* Create the GUI */
  create_ui (&data);

  data.current_window = data.main_content;

  /* Instruct the bus to emit signals for each received message, and connect to the interesting signals */
  bus = gst_element_get_bus (data.playbin);
  gst_bus_add_signal_watch (bus);
  g_signal_connect (G_OBJECT (bus), "message::error", (GCallback)error_cb, &data);
  g_signal_connect (G_OBJECT (bus), "message::eos", (GCallback)eos_cb, &data);
  g_signal_connect (G_OBJECT (bus), "message::state-changed", (GCallback)state_changed_cb, &data);
  g_signal_connect (G_OBJECT (bus), "message::duration-changed", (GCallback)duration_changed_cb, &data);
  gst_object_unref (bus);

  /* Start playing */
  ret = gst_element_set_state (data.playbin, GST_STATE_PLAYING);
  if (ret == GST_STATE_CHANGE_FAILURE) {
    g_printerr ("Unable to set the pipeline to the playing state.\n");
    gst_object_unref (data.playbin);
    gst_object_unref (videosink);
    return -1;
  }

  /* Register a function that GLib will call every second */
  g_timeout_add_seconds (1, (GSourceFunc)refresh_ui, &data);

  /* Start the GTK main loop. We will not regain control until gtk_main_quit is called. */
  gtk_main ();

  /* Free resources */
  free(config_path);
  free(save_location);
  gst_element_set_state (data.playbin, GST_STATE_NULL);
  gst_object_unref (data.playbin);
  gst_object_unref (videosink);

  curl_global_cleanup();
  
  return 0;
}

static void toggle_folder (GtkWidget *button, GtkPopover* popover)
{
  if (gtk_widget_get_visible(GTK_WIDGET(popover)))
  {
    gtk_popover_popdown(popover);
  }
  else
  {
    gtk_popover_popup(popover);
  }
  return;
}

/* This function is called when the PLAY button is clicked */
static void play_cb (GtkButton *button, CustomData *data) 
{
  GstState state = -1;
  gst_element_get_state(data->playbin, &state, NULL, (gint64)(0.5 * GST_SECOND));
  GtkWidget *image = gtk_button_get_image(GTK_BUTTON(data->toggle_play_button));

  gtk_image_set_from_icon_name(GTK_IMAGE(image), "media-playback-pause", GTK_ICON_SIZE_SMALL_TOOLBAR);

  gst_element_set_state (data->playbin, GST_STATE_PLAYING);
}

/* This function is called when the PAUSE button is clicked */
static void pause_cb (GtkButton *button, CustomData *data) 
{
  GstState state = -1;
  gst_element_get_state(data->playbin, &state, NULL, (gint64)(0.5 * GST_SECOND));
  GtkWidget *image = gtk_button_get_image(GTK_BUTTON(data->toggle_play_button));

  gtk_image_set_from_icon_name(GTK_IMAGE(image), "media-playback-start", GTK_ICON_SIZE_SMALL_TOOLBAR);

  gst_element_set_state (data->playbin, GST_STATE_PAUSED);
}

/* This function is called when the STOP button is clicked */
static void stop_cb (GtkButton *button, CustomData *data) {
  gst_element_set_state (data->playbin, GST_STATE_READY);
}

static void reset_cb (GtkButton *button, CustomData *data)
{
  GtkWidget *image = gtk_button_get_image(GTK_BUTTON(data->toggle_play_button));
  stop_cb(NULL, data);
  pause_cb(NULL, data);
  play_cb(NULL, data);
}

/* This function is called when the main window is closed */
static void delete_event_cb (GtkWidget *widget, GdkEvent *event, CustomData *data) {
  stop_cb (NULL, data);
  gtk_main_quit ();
}

static void toggle_play (GtkButton *button, CustomData *data)
{
  GstState state = -1;
  gst_element_get_state(data->playbin, &state, NULL, (gint64)(0.5 * GST_SECOND));

  if(state != GST_STATE_PLAYING)
  {
    play_cb(NULL, data);
  }
  else
  {
    pause_cb(NULL, data);
  }
}

gboolean toggle_full_screen(GtkWidget *widget, GdkEventKey *event, gpointer user_data)
{
  CustomData *data = (CustomData *)user_data;

  if (event->state & GDK_CONTROL_MASK && gdk_keyval_to_lower(event->keyval) == GDK_KEY_f)
  {
    if(fullscreen)
    {
      gtk_widget_show(data->controls);
      gtk_widget_show(data->menu_hbox);
      gtk_window_unfullscreen(GTK_WINDOW(widget));
    }
    else
    {
      gtk_widget_hide(data->controls);
      gtk_widget_hide(data->menu_hbox);
      gtk_window_fullscreen(GTK_WINDOW(widget));
    }
    fullscreen = !fullscreen;
  }
  return FALSE;
}

/* This function is called when the slider changes its position. We perform a seek to the
 * new position here. */
static void slider_cb (GtkRange *range, CustomData *data) {

  gint64 now = g_get_monotonic_time(); // this returns microseconds

  if (now - data->last_seek_time < 100000)
    return;

  data->last_seek_time = now;

  gdouble value = gtk_range_get_value (GTK_RANGE (data->slider));
  gst_element_seek_simple (data->playbin, GST_FORMAT_TIME, GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
      (gint64)(value * GST_SECOND));
}

static void process_files(GtkWidget *button, CustomData *data)
{
  stop_cb(NULL, data);

  gint res = gtk_dialog_run(GTK_DIALOG(data->folder_dialog));

  if (res == GTK_RESPONSE_ACCEPT)
  {
    data->playlist = gtk_file_chooser_get_uris(GTK_FILE_CHOOSER(data->folder_dialog));
    data->list_size = g_slist_length(data->playlist);
  }

  gtk_widget_hide(data->folder_dialog);

  update_playbin(data); // this call should start playing the first file in the list

  data->duration = GST_CLOCK_TIME_NONE; // this is apparently required for the slider / ui to reset or something lik ethat maybe (not sure)

  pause_cb(NULL, data);
  play_cb(NULL, data);
}

/* This creates most of  the GTK+ widgets that compose our application, and registers the callbacks  */
static void create_ui (CustomData *data) {
  GtkWidget *main_box;     /* VBox to hold main_hbox and the controls */
  GtkWidget *main_hbox;    /* HBox to hold the video sink and the stream info text widget */
  GtkWidget *reset_button, *home_button, *options_button, *playlists_button, *search_window_button, *set_save_location_button; /* Buttons */
  GtkWidget *previous_button, *next_button;
  GtkWidget *volume_slider;
  GtkWidget *loading_spinner_main_box;
  GtkWidget *loading_spinner_button;
  GtkWidget *loading_spinner_popover;

  // top menu widgets 
  GtkWidget *menu_popover; /*popover to show folder selection menu / button*/
  GtkWidget *select_file; /* button to open file chooser dialog*/
  GtkWidget *settings; // button to switch window
  GtkWidget *popover_box;
  GtkWidget *search_box;

  // search window widgets

  GtkWidget *search_sw = gtk_scrolled_window_new(NULL, NULL);

  data->swScrollWindow = search_sw;

  data->swMainVbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

  data->swResultsBox = gtk_flow_box_new();
  gtk_widget_set_vexpand(data->swResultsBox, FALSE);// this line and below were suggested by AI/chatgpt
  gtk_widget_set_hexpand(data->swResultsBox, TRUE);
  gtk_flow_box_set_selection_mode(GTK_FLOW_BOX(data->swResultsBox), GTK_SELECTION_NONE);

  gtk_box_pack_start(GTK_BOX(data->swMainVbox), data->swResultsBox, FALSE, FALSE, 0);// this line was suggested by AI

  gtk_container_add(GTK_CONTAINER(search_sw), data->swMainVbox);

  // --------------------------- section end -------------------------------------

  // playlist window widgets

  GtkWidget *playlistScrollWindowMainBox;
  GtkWidget *download_list_button;
  GtkWidget *history_list_button;

  data->playlistScrollWindow = gtk_scrolled_window_new(NULL, NULL);

  // this box holds all of the menu widgets as well as the playlist scroll window widgets
  data->playlistMainHbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  
  data->playlistMenuVbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  data->playlistResultsFlowBox = gtk_flow_box_new();
  gtk_flow_box_set_filter_func(GTK_FLOW_BOX(data->playlistResultsFlowBox), flowbox_filter_func  , data, NULL);
  gtk_widget_set_valign(data->playlistResultsFlowBox, GTK_ALIGN_START);
  playlistScrollWindowMainBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  data->historyListFlowBox = gtk_flow_box_new();
  gtk_widget_set_valign(data->historyListFlowBox, GTK_ALIGN_START);

  data->playlist_search_entry = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(data->playlist_search_entry), "Search downloads...");
  gtk_box_pack_start(GTK_BOX(data->playlistMenuVbox), data->playlist_search_entry, FALSE, FALSE, 5);
  g_signal_connect(data->playlist_search_entry, "changed", G_CALLBACK(filter_downloads), data);

	download_list_button = gtk_button_new_with_label("All downloads");
  gtk_widget_set_name(download_list_button, "all_downloads_button"); // setting name for switch_windows to work (same thing below)

  history_list_button = gtk_button_new_with_label("History");
  gtk_widget_set_name(history_list_button, "history_list_button");

  gtk_container_add(GTK_CONTAINER(data->playlistScrollWindow), playlistScrollWindowMainBox);

	gtk_box_pack_start(GTK_BOX(data->playlistMainHbox), data->playlistMenuVbox, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(data->playlistMainHbox), data->playlistScrollWindow, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(data->playlistMenuVbox), download_list_button, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(data->playlistMenuVbox), history_list_button, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(playlistScrollWindowMainBox), data->playlistResultsFlowBox, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(playlistScrollWindowMainBox), data->historyListFlowBox, TRUE, TRUE, 0);

  gtk_widget_hide(data->historyListFlowBox);

  // ---------------------------- section end ------------------------------------

  // main / home window widgets

  data->mainWindow = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  g_signal_connect (G_OBJECT (data->mainWindow), "delete-event", G_CALLBACK (delete_event_cb), data);
  g_signal_connect(G_OBJECT(data->mainWindow), "key-press-event", G_CALLBACK(toggle_full_screen), data);

  search_box = gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(search_box), "Search");
  g_signal_connect (G_OBJECT (search_box), "activate", G_CALLBACK(submit_search), data);

  char *beanify_image_path = g_build_filename(save_location, "beanify_image.png", NULL);
  beanify_pixbuf = gdk_pixbuf_new_from_file_at_scale(beanify_image_path, 17, 17, TRUE, NULL);
  free(beanify_image_path);
  beanify_image = gtk_image_new_from_pixbuf(beanify_pixbuf);

  loading_spinner_main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  loading_spinner_button = gtk_button_new();
  gtk_button_set_relief(GTK_BUTTON(loading_spinner_button), GTK_RELIEF_NONE);
  loading_spinner = gtk_spinner_new();
  gtk_container_add(GTK_CONTAINER(loading_spinner_button), loading_spinner_main_box);
  gtk_box_pack_start(GTK_BOX(loading_spinner_main_box), loading_spinner, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(loading_spinner_main_box), beanify_image, TRUE, TRUE, 0);

  previous_button = gtk_button_new_from_icon_name("media-seek-backward", GTK_ICON_SIZE_SMALL_TOOLBAR);
  g_signal_connect (G_OBJECT (previous_button), "clicked", G_CALLBACK (seek_previous), data);

  next_button = gtk_button_new_from_icon_name("media-seek-forward", GTK_ICON_SIZE_SMALL_TOOLBAR);
  g_signal_connect (G_OBJECT (next_button), "clicked", G_CALLBACK (seek_next), data);

  data->toggle_play_button = gtk_button_new_from_icon_name("media-playback-pause", GTK_ICON_SIZE_SMALL_TOOLBAR);
  g_signal_connect (G_OBJECT (data->toggle_play_button), "clicked", G_CALLBACK (toggle_play), data);

  reset_button = gtk_button_new_from_icon_name ("view-refresh-symbolic", GTK_ICON_SIZE_SMALL_TOOLBAR);
  g_signal_connect (G_OBJECT (reset_button), "clicked", G_CALLBACK (reset_cb), data);

  options_button = gtk_button_new_from_icon_name("format-justify-fill-symbolic", GTK_ICON_SIZE_LARGE_TOOLBAR);

  home_button = gtk_button_new_from_icon_name("go-home", GTK_ICON_SIZE_LARGE_TOOLBAR);
  gtk_widget_set_name(home_button, "home_button");
  gtk_widget_set_halign(home_button, GTK_ALIGN_START);
  gtk_button_set_relief(GTK_BUTTON(home_button), GTK_RELIEF_NONE);
  g_signal_connect(G_OBJECT (home_button), "clicked", G_CALLBACK(switch_windows), data);

  volume_slider = gtk_volume_button_new();
  g_signal_connect(G_OBJECT (volume_slider), "value-changed", G_CALLBACK(change_volume), data);

  // setting volume slider's initial value(has to be done manually i think so there it is)
  gdouble initial_volume_value = -1.0;
  g_object_get(G_OBJECT(data->playbin), "volume", &initial_volume_value, NULL);
  gtk_scale_button_set_value(GTK_SCALE_BUTTON(volume_slider), initial_volume_value);

  // this widget is global
  progress_info_bar = gtk_info_bar_new();
  gtk_info_bar_add_button(GTK_INFO_BAR(progress_info_bar), ("close"), GTK_RESPONSE_OK);
  g_signal_connect(G_OBJECT(progress_info_bar), "response", G_CALLBACK(gtk_widget_hide), NULL);
  progress_bar_content_area = gtk_info_bar_get_content_area(GTK_INFO_BAR(progress_info_bar));
  progress_label = gtk_label_new("beanify music player");
  gtk_label_set_line_wrap(GTK_LABEL(progress_label), TRUE);
  gtk_container_add(GTK_CONTAINER(progress_bar_content_area), progress_label);

  menu_popover = gtk_popover_new(options_button);

  // folder dialog for choosing / importing videos / files
  data->folder_dialog = gtk_file_chooser_dialog_new("Open file", GTK_WINDOW(data->mainWindow), GTK_FILE_CHOOSER_ACTION_OPEN, "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
  gtk_file_chooser_set_select_multiple(GTK_FILE_CHOOSER(data->folder_dialog), TRUE);
  
  select_file = gtk_button_new_with_label("Select files"); 
  gtk_widget_set_visible(select_file, TRUE);

  set_save_location_button = gtk_button_new_with_label("Set save location(WIP)");
  gtk_widget_set_visible(set_save_location_button, TRUE);

  settings = gtk_button_new_with_label("Settings (WIP)");
  gtk_widget_set_visible(settings, TRUE);

  playlists_button = gtk_button_new_with_label("Playlists(WIP)");
	gtk_widget_set_name(playlists_button, "playlists_window_button");
  gtk_widget_set_visible(playlists_button, TRUE);

  search_window_button = gtk_button_new_with_label("Search window");
  gtk_widget_set_name(search_window_button, "search_window_button");
  gtk_widget_set_visible(search_window_button, TRUE);

  // creating menu box/es (adding children to widgets)

  popover_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

  gtk_widget_set_visible(popover_box, TRUE);

  gtk_container_add(GTK_CONTAINER(menu_popover), popover_box); // adding box to popover

  gtk_box_pack_start(GTK_BOX(popover_box), select_file, FALSE, FALSE, 3);
  gtk_box_pack_start(GTK_BOX(popover_box), set_save_location_button, FALSE, FALSE, 3);
  gtk_box_pack_start(GTK_BOX(popover_box), playlists_button, FALSE, FALSE, 3);
  gtk_box_pack_start(GTK_BOX(popover_box), search_window_button, FALSE, FALSE, 3);
  gtk_box_pack_start(GTK_BOX(popover_box), settings, FALSE, FALSE, 3);

  // connecting custom signals

  g_signal_connect(G_OBJECT (select_file), "clicked", G_CALLBACK(process_files), data);
  g_signal_connect(G_OBJECT (options_button), "clicked", G_CALLBACK(toggle_folder), menu_popover);
  g_signal_connect(G_OBJECT (playlists_button), "clicked", G_CALLBACK(switch_windows), data);
  g_signal_connect(G_OBJECT (settings), "clicked", G_CALLBACK(switch_windows), data);
  g_signal_connect(G_OBJECT (search_window_button), "clicked", G_CALLBACK(switch_windows), data);
  g_signal_connect(G_OBJECT (set_save_location_button), "clicked", G_CALLBACK(set_save_location), data);
  g_signal_connect(G_OBJECT (history_list_button), "clicked", G_CALLBACK(switch_windows), data);
  g_signal_connect(G_OBJECT (download_list_button), "clicked", G_CALLBACK(switch_windows), data);

  // premade code below (with some slight modificatifons here and there)

  data->slider = gtk_scale_new_with_range (GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);
  gtk_scale_set_draw_value (GTK_SCALE (data->slider), 0);
  data->slider_update_signal_id = g_signal_connect (G_OBJECT (data->slider), "value-changed", G_CALLBACK (slider_cb), data);

  data->controls = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_pack_start (GTK_BOX (data->controls), volume_slider, FALSE, FALSE, 2);
  gtk_box_pack_start (GTK_BOX (data->controls), previous_button, FALSE, FALSE, 2);
  gtk_box_pack_start (GTK_BOX (data->controls), data->toggle_play_button, FALSE, FALSE, 2);
  gtk_box_pack_start (GTK_BOX (data->controls), next_button, FALSE, FALSE, 2);
  gtk_box_pack_start (GTK_BOX (data->controls), data->slider, TRUE, TRUE, 2);
  gtk_box_pack_start (GTK_BOX (data->controls), reset_button, FALSE, FALSE, 2);

  data->menu_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_pack_start(GTK_BOX(data->menu_hbox), options_button, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(data->menu_hbox), loading_spinner_button, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(data->menu_hbox), search_box, TRUE, TRUE, 0);
  gtk_box_pack_start(GTK_BOX(data->menu_hbox), home_button, FALSE, FALSE, 0);

  main_hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_pack_start (GTK_BOX (main_hbox), data->sink_widget, TRUE, TRUE, 0);

  data->main_content = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_pack_start (GTK_BOX (data->main_content), main_hbox, TRUE, TRUE, 0);
  gtk_box_pack_start (GTK_BOX (data->main_content), data->controls, FALSE, FALSE, 0);

  main_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_box_pack_start (GTK_BOX (main_box), data->menu_hbox, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX(main_box), progress_info_bar, FALSE, FALSE, 0);
  gtk_box_pack_start (GTK_BOX (main_box), data->main_content, TRUE, TRUE, 0);
  gtk_box_pack_start (GTK_BOX (main_box), search_sw, TRUE, TRUE, 0);
	gtk_box_pack_start (GTK_BOX (main_box), data->playlistMainHbox, TRUE, TRUE, 0);
  gtk_container_add (GTK_CONTAINER (data->mainWindow), main_box);
  gtk_window_set_default_size (GTK_WINDOW (data->mainWindow), 640, 480);

  gtk_widget_show_all (data->mainWindow);
  gtk_widget_hide(progress_info_bar);
  gtk_widget_hide(search_sw);
  gtk_widget_hide(loading_spinner);
	gtk_widget_hide(data->playlistMainHbox);
}

/* This function is called periodically to refresh the GUI */
static gboolean refresh_ui (CustomData *data) {
  gint64 current = -1;

  /* We do not want to update anything unless we are in the PAUSED or PLAYING states */
  if (data->state < GST_STATE_PAUSED)
    return TRUE;

  /* If we didn't know it yet, query the stream duration */
  if (!GST_CLOCK_TIME_IS_VALID (data->duration)) {
    if (!gst_element_query_duration (data->playbin, GST_FORMAT_TIME, &data->duration)) {
      g_printerr ("Could not query current duration.\n");
    } else {
      /* Set the range of the slider to the clip duration, in SECONDS */
      gtk_range_set_range (GTK_RANGE (data->slider), 0, (gdouble)data->duration / GST_SECOND);
    }
  }

  if (gst_element_query_position (data->playbin, GST_FORMAT_TIME, &current)) {
    /* Block the "value-changed" signal, so the slider_cb function is not called
     * (which would trigger a seek the user has not requested) */
    g_signal_handler_block (data->slider, data->slider_update_signal_id);
    /* Set the position of the slider to the current pipeline position, in SECONDS */
    gtk_range_set_value (GTK_RANGE (data->slider), (gdouble)current / GST_SECOND);
    /* Re-enable the signal */
    g_signal_handler_unblock (data->slider, data->slider_update_signal_id);
  }
  return TRUE;
}

/* This function is called when an error message is posted on the bus */
static void error_cb (GstBus *bus, GstMessage *msg, CustomData *data) {
  GError *err;
  gchar *debug_info;

  /* Print error details on the screen */
  gst_message_parse_error (msg, &err, &debug_info);
  g_printerr ("Error received from element %s: %s\n", GST_OBJECT_NAME (msg->src), err->message);
  g_printerr ("Debugging information: %s\n", debug_info ? debug_info : "none");
  g_clear_error (&err);
  g_free (debug_info);

  /* Set the pipeline to READY (which stops playback) */
  stop_cb(NULL, data);
  pause_cb(NULL, data);
}

/* This function is called when an End-Of-Stream message is posted on the bus.
 * We just set the pipeline to READY (which stops playback) */
static void eos_cb (GstBus *bus, GstMessage *msg, CustomData *data) {

  g_print ("End-Of-Stream reached.\n");

  gst_element_set_state (data->playbin, GST_STATE_NULL);
  gst_element_get_state (data->playbin, NULL, NULL, GST_CLOCK_TIME_NONE);

  data->current_song++;
  update_playbin(data);

  data->duration = GST_CLOCK_TIME_NONE;
  gtk_range_set_value(GTK_RANGE(data->slider), 0);

  play_cb(NULL, data);
}

/* This function is called when the pipeline changes states. We use it to
 * keep track of the current state. */
static void state_changed_cb (GstBus *bus, GstMessage *msg, CustomData *data) {
  GstState old_state, new_state, pending_state;
  gst_message_parse_state_changed (msg, &old_state, &new_state, &pending_state);
  if (GST_MESSAGE_SRC (msg) == GST_OBJECT (data->playbin)) {
    data->state = new_state;
    g_print ("State set to %s\n", gst_element_state_get_name (new_state));
    if (old_state == GST_STATE_READY && new_state == GST_STATE_PAUSED) {
      /* For extra responsiveness, we refresh the GUI as soon as we reach the PAUSED state */
      refresh_ui (data);
    }
  }
}

static void switch_windows(
  GtkButton* self,
  CustomData *data
)
{
  // this function basically gets the name of each button and acts accordingly to switch to their respective windows

  if (strcmp((char *)gtk_widget_get_name(GTK_WIDGET(self)), "home_button") == 0)
  {
    gtk_widget_hide(data->current_window);
    gtk_widget_show_all(data->main_content);
    data->current_window = data->main_content;
  }
  
  if (strcmp((char *)gtk_widget_get_name(GTK_WIDGET(self)), "search_window_button") == 0)
  {
    gtk_widget_hide(data->current_window);
    gtk_widget_show_all(data->swScrollWindow);
    data->current_window = data->swScrollWindow;
  }

  if (strcmp((char *)gtk_widget_get_name(GTK_WIDGET(self)), "playlists_window_button") == 0)
  {
		load_playlist_widgets(data);
    gtk_widget_hide(data->current_window);
    gtk_widget_show_all(data->playlistMainHbox);
    gtk_widget_hide(data->historyListFlowBox);
    data->current_window = data->playlistMainHbox;
    data->playlist_current_window = data->playlistResultsFlowBox;
  }

  if (strcmp((char *)gtk_widget_get_name(GTK_WIDGET(self)), "all_downloads_button") == 0)
  {
    load_playlist_widgets(data);
    gtk_widget_hide(data->playlist_current_window);
    gtk_widget_show_all(data->playlistResultsFlowBox);
    data->playlist_current_window = data->playlistResultsFlowBox;  
  }

  if (strcmp((char *)gtk_widget_get_name(GTK_WIDGET(self)), "history_list_button") == 0)
  {
    load_playlist_widgets(data);
    gtk_widget_hide(data->playlist_current_window);
    gtk_widget_show_all(data->historyListFlowBox);
    data->playlist_current_window = data->historyListFlowBox;
  }

  return;
}

void update_playbin(CustomData *data)
{
  // checking if list is empty or current song is out of bounds
  if (data->list_size == 0 || data->current_song < 0 || data->current_song >= data->list_size)
  {
    data->current_song = 0;
    return;
  }

  GSList *ptr;

  ptr = data->playlist;

  // seek to current song
  for (int i = 0; i < data->current_song; i++)
  {
    ptr = ptr->next;
  }

  // updating playbin (not sure why theres no stop_cb / play_cb calls here probably was done in the function that called this one
  g_object_set (data->playbin, "uri", (char *)ptr->data, NULL);

  gchar *filename = g_filename_from_uri((char *)ptr->data, NULL, NULL);

  char new_entry[512];
  snprintf(new_entry, 512, "%s\n", filename); // adding newline to the new history entry

  // updating history.txt
  remove_history_duplicates(save_location, new_entry);

  return;
}

void seek_previous(GtkWidget *button, CustomData *data)
{
  data->current_song--;
  stop_cb(NULL, data);
  update_playbin(data);
  play_cb(NULL, data);
}

void seek_next(GtkWidget *button, CustomData *data)
{
  data->current_song++;
  stop_cb(NULL, data);
  update_playbin(data);
  play_cb(NULL, data);
}

void
change_volume (
  GtkScaleButton* self,
  gdouble value,
  CustomData *data
)
{
  // this is called every time the value changes in the volume slider widget
  gdouble volume_value = gtk_scale_button_get_value(GTK_SCALE_BUTTON(self));

  g_object_set(data->playbin, "volume", volume_value, NULL);

  return;
}

static size_t write_cb(void *ptr, size_t size, size_t nmemb, void *stream)
{
  size_t written = fwrite(ptr, size, nmemb, (FILE *)stream);
  return written;
}

void get_json(const char *query, char *json_filename, CustomData *data)
{
  // setting up the url string

    char command[1024];

    #ifdef _WIN32
        snprintf(command, sizeof(command),
            "yt-dlp.exe -J --flat-playlist ytsearch5:\"%s\"", query);
    #else
        snprintf(command, sizeof(command),
            "yt-dlp -J --flat-playlist ytsearch5:\"%s\"", query);
    #endif

    FILE *pipe = popen(command, "r");
    if (!pipe) {
        printf("Failed to run yt-dlp\n");
        return;
    }

    FILE *json_file = fopen(json_filename, "w");
    if (!json_file) {
        printf("Failed to open json file\n");
        pclose(pipe);
        return;
    }

    char buffer[1024];

    while (fgets(buffer, sizeof(buffer), pipe))
    {
        fputs(buffer, json_file);
    }

    fclose(json_file);
    pclose(pipe);
}

char *set_image_name(CustomData *data)
{
  // WARNING !!!!!!!!!! this functions does not call free()

  if(imgcounter >= max_results)
  {
    printf("maximum amount of images/searches is %d!!!(for now)\n", max_results);
    return NULL;
  }


  char *image_name = malloc(16);

  snprintf(image_name, 16, "%d%s", imgcounter, ".jpeg");

  char *full_path = g_build_filename(save_location, image_name, NULL);

  free(image_name);

  imgcounter++;

  return full_path;

}

void
submit_search (
  GtkEntry* self,
  gpointer user_data
)
{
  CustomData *data = (CustomData *)user_data;

  if (already_searching)
  {
    printf("already searching!!!\n");
    return;
  }

  already_searching = true;

  // switching from the bean image to the loading spinner
  gtk_widget_hide(beanify_image);
  gtk_widget_show_all(loading_spinner);
  gtk_spinner_start(GTK_SPINNER(loading_spinner));

  // resetting this so that set_image_name works properly(its a pretty fragile function)
  imgcounter = 0;

  if (!first_search) // this too could probably be done better idk
  {
    free_search_data(data);
    cJSON_Delete(data->json_data);
  }
  
  // now i have to downloda the json with another thread!!!

  data->search_query = (char *)gtk_entry_get_text(self);

  g_thread_new("submit_search", submit_search_thread_function, user_data);

  return;
}

void *submit_search_thread_function(void *data_pointer)
{
  CustomData *data = (CustomData *)data_pointer;

  char *json_full_path = g_build_filename(save_location, "search_data.json", NULL);

  get_json(data->search_query, json_full_path, data);

  //converting json file to string so i can parse it into a cJSON struct

  char *json_string = json_to_string(json_full_path);

  data->json_data = cJSON_Parse(json_string);  

  free(json_full_path); // same as below but with g_build_filename
  free(json_string); // json_to_string function does not call free() so i have to do it manually
  
  //showing thumbnails / titles (probably have to make a nicer window for the search results)

  extract_from_json(data->json_data);

  show_search(data_pointer);

}

void download_thumbnail(char *image_url, CustomData *data)
{
  CURL *curl;

  curl = curl_easy_init();

  if (!curl)
  {
    printf("could not initiate curl in function download_thumbnails\n");
    return;
  }
  
  char *img_filename = set_image_name(data);

  FILE *img = fopen(img_filename, "wb");

  if (!img)
  {
    printf("could not create img file in function download_thumbnails\n");
  }

  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);

  curl_easy_setopt(curl, CURLOPT_WRITEDATA, img);

  curl_easy_setopt(curl, CURLOPT_URL, image_url);

  /* Switch on full protocol/debug output while testing */
  //curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
 
  /* disable progress meter, set to 0L to enable it */
  //curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 1L);

  curl_easy_perform(curl);

  curl_easy_cleanup(curl);

  fclose(img);

  free(img_filename);
}

gboolean flowbox_filter_func(GtkFlowBoxChild *child, gpointer user_data)
{
  // this functoin and the filter_downloads func were completely made by chatgpt also i used chatgpt to suggest how to layout the flowbox correctly
    CustomData *data = user_data;

    const char *search = gtk_entry_get_text(GTK_ENTRY(data->playlist_search_entry));
    gchar *search_lower = g_ascii_strdown(search, -1);

    GtkWidget *button = gtk_bin_get_child(GTK_BIN(child));

    const char *title = g_object_get_data(G_OBJECT(button), "full_title");

    gboolean visible = TRUE;

    if (search && strlen(search) > 0)
    {
        gchar *title_lower = g_ascii_strdown(title, -1);

        visible = g_strrstr(title_lower, search_lower) != NULL;

        g_free(title_lower);
    }

    g_free(search_lower);

    return visible;
}

void filter_downloads(GtkEntry *entry, gpointer user_data)
{
    CustomData *data = user_data;

    gtk_flow_box_invalidate_filter(
        GTK_FLOW_BOX(data->playlistResultsFlowBox)
    );
}

void initialize_app_folders(void)
{
    FILE *fptr = fopen(config_path, "w");
    fwrite(save_location, 1, strlen(save_location), fptr);
    fclose(fptr);

    char *download_folder_path = g_build_filename(save_location, "downloads", NULL);
    mkdir(download_folder_path, 0777);
    free(download_folder_path);

    char *thumbnails_folder_path = g_build_filename(save_location, "thumbnails", NULL);
    mkdir (thumbnails_folder_path, 0777);
    free(thumbnails_folder_path);

    char *history_text_file = g_build_filename(save_location, "history.txt", NULL);
    fptr = fopen(history_text_file, "w");
    fclose(fptr);
    free(history_text_file);

    char *sorted_history_txt = g_build_filename(save_location, "sorted_history.txt", NULL);
    fptr = fopen(sorted_history_txt, "w");
    fclose(fptr);
    free(sorted_history_txt);

    char *download_data_json = g_build_filename(save_location, "download_data.json", NULL);
    fptr = fopen(download_data_json, "w");
    fclose(fptr);
    free(download_data_json);
}

void *show_search(void *data_pointer)
{

  CustomData *data = (CustomData *)data_pointer;

  imgcounter = 0;

  for(int i = 0; i < actual_results; i++)
  {
    download_thumbnail(search_data[i].small_thumbnail->valuestring, (CustomData *)data_pointer);
  }

  g_idle_add(load_sw_widgets, ((void *)data));

;  return NULL;
}

void free_search_data(void *user_data)
{
    // this function was made by chatgpt, apparently i couldn't delete the vboxes attached to the flowbox and had to do this instead or something like that
    
    CustomData *data = (CustomData *)user_data;

    GList *children, *iter;

    children = gtk_container_get_children(GTK_CONTAINER(data->swResultsBox));

    for (iter = children; iter != NULL; iter = g_list_next(iter))
    {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }

    g_list_free(children);

}

void free_playlist_data(void *user_data)
{
  // this function was made by chatgpt

	CustomData *data = (CustomData *)user_data;

	GList *children, *iter;

	children = gtk_container_get_children(GTK_CONTAINER(data->playlistResultsFlowBox));

	for (iter = children; iter != NULL; iter = g_list_next(iter))
	{
		gtk_widget_destroy(GTK_WIDGET(iter->data));
	}

	g_list_free(children);

}

static void show_search_window (GtkButton *button, CustomData *data)
{
  gtk_widget_hide(data->main_content); // should probably switch this to current_window
  gtk_widget_show_all(data->swScrollWindow);
  return;
}

gboolean load_sw_widgets(gpointer data_pointer)
{
  CustomData *data = ((CustomData *)data_pointer);

  imgcounter = 0;

  // creating search widgets 
  for (int i = 0; i < actual_results; i++)
  {
    char *thumbnail_filename = set_image_name(data); // i guess 'i' coincides with x.jpeg

    data->search_thumbnails[i] = gtk_image_new_from_file(thumbnail_filename);

    data->download_video_buttons[i] = gtk_button_new_with_label("Download video");
    g_signal_connect(G_OBJECT(data->download_video_buttons[i]), "clicked", G_CALLBACK(video_click_callback), &search_data[i]);

    data->download_mp3_buttons[i] = gtk_button_new_with_label("Download mp3");
    g_signal_connect(G_OBJECT(data->download_mp3_buttons[i]), "clicked", G_CALLBACK(download_mp3_callback), &search_data[i]);

    data->search_titles[i] = gtk_label_new(search_data[i].title->valuestring); 

    data->swVboxes[i] = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    data->swButtonHboxes[i] = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign(data->swButtonHboxes[i], GTK_ALIGN_CENTER);

    gtk_box_pack_start(GTK_BOX(data->swButtonHboxes[i]), data->download_mp3_buttons[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->swButtonHboxes[i]), data->download_video_buttons[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->swVboxes[i]), data->swButtonHboxes[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->swVboxes[i]), data->search_thumbnails[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->swVboxes[i]), data->search_titles[i], FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(data->swResultsBox), data->swVboxes[i]);

    free(thumbnail_filename);
  }

  // updating variables + hiding current window + showing search window
  first_search = false;

  already_searching = false;

  gtk_spinner_stop(GTK_SPINNER(loading_spinner));
  gtk_widget_hide(loading_spinner);
  gtk_widget_show_all(beanify_image);
	
  gtk_widget_hide(data->current_window);

	data->current_window = data->swScrollWindow;

  gtk_widget_show_all(data->swScrollWindow);

  return G_SOURCE_REMOVE;
}

void *download_video(void *data_pointer)
{
  // initalizing stuff
  youtube_search_data_struct *search_data = (youtube_search_data_struct *)data_pointer;

  char progress_buffer[512];
  memset(progress_buffer, 0, 512);

  char *video_url = search_data->id->valuestring;
  FILE *pipe_ptr;
  int pclose_ret;

  char *output_location = g_build_filename(save_location, "output.txt", NULL);

  FILE *output = fopen(output_location, "w");

  free(output_location);

  char command[512];

  #ifdef _WIN32
  snprintf(command, 512, "yt-dlp.exe -f \"bestvideo[height<=720]+bestaudio/best[height<=720]\" -t mp4 --cookies-from-browser chrome --newline -o \"%sdownloads\\%%(id)s.%%(ext)s\" -o thumbnail:\"%sthumbnails/%%(id)s.%%(ext)s\" -- \"%s\"", save_location, save_location, video_url); 
  #else
  snprintf(command, 512, "yt-dlp -f \"bestvideo[height<=720]+bestaudio/best[height<=720]\" -t mp4 --cookies-from-browser chrome --newline -o \"%sdownloads/%%(id)s.%%(ext)s\" -o thumbnail:\"%sthumbnails/%%(id)s.%%(ext)s\" -- \"%s\"", save_location, save_location, video_url);  
  #endif

  pipe_ptr = popen(command, "r");

  gtk_widget_show_all(progress_info_bar);

  while(fgets(progress_buffer, 512, pipe_ptr))
  {
    if(strstr(progress_buffer, "[download]"))
    {
      // updates progress label if the output line contains [download]
      char *temp = strdup(progress_buffer);
      g_idle_add(update_progress_label, temp);
    }
    //todo : if some error is encountered, attempt to fix and log output (specifically the cookies from browser error or also any errors where the download could have been interrupted)
    fwrite(progress_buffer, 1, strlen(progress_buffer), output);
  }

  pclose_ret = pclose(pipe_ptr);

  if(pclose_ret == -1)
  {
	  printf("some error with pclose");
  }

  fclose(output);

  // after that the video should be downloaded
  
  char *temp = strdup("beanify music player");

  store_video_data(*search_data);
  store_thumbnail(search_data->thumbnail_id, search_data->id->valuestring);

  g_idle_add(update_progress_label, temp);
  g_idle_add(stop_spinner_idle, NULL);
  g_idle_add(hide_progress_bar_idle, NULL);

  already_downloading = false;

  return NULL;
}

gboolean stop_spinner_idle(void *data_pointer)
{
  gtk_spinner_stop(GTK_SPINNER(loading_spinner));
  gtk_widget_hide(loading_spinner);
  gtk_widget_show_all(beanify_image);
  return G_SOURCE_REMOVE;
}

gboolean hide_progress_bar_idle(void *data_pointer)
{
  gtk_widget_hide(progress_info_bar);
  return G_SOURCE_REMOVE;
}

bool extract_from_json(cJSON *json)
{
    cJSON *entries = cJSON_GetObjectItemCaseSensitive(json, "entries");

    cJSON *id, *title, *duration, *type, *thumbnails, *small_thumbnail;

    if (!cJSON_IsArray(entries))
    {
        printf("json structure incorrect, entries does not seem to be an array");
        return false;
    }

    if (!entries->child)
    {
        printf("json structure incorrect, first item in entries array seems to be NULL\n");
        return false;
    }

    int i = 0;
    
    for (cJSON *ptr = entries->child; ptr != NULL; ptr = ptr->next)
    {
        id = cJSON_GetObjectItemCaseSensitive(ptr, "id");
        title = cJSON_GetObjectItemCaseSensitive(ptr, "title");
        duration = cJSON_GetObjectItemCaseSensitive(ptr, "duration");
        type = cJSON_GetObjectItemCaseSensitive(ptr, "ie_key");
        thumbnails = cJSON_GetObjectItemCaseSensitive(ptr, "thumbnails");

        if (!cJSON_IsString(id) || !cJSON_IsString(title) || !cJSON_IsString(type) || !cJSON_IsNumber(duration) || !cJSON_IsArray(thumbnails) || !cJSON_IsObject(thumbnails->child))
        {
            printf("incorrect json structure, !cJSON_IsString(id) || !cJSON_IsString(title) || !cJSON_IsString(type) || !cJSON_IsNumber(duration) || !cJSON_IsArray(thumbnails) || !cJSON_IsObject(thumbnails->child) failed\nthis could also mean the result is not a video (maybe a playlist or a channel), support for these results has not been added\n");
            continue;
        }

        small_thumbnail = cJSON_GetObjectItemCaseSensitive(thumbnails->child, "url");

        if(!cJSON_IsString(small_thumbnail))
        {
            printf("incorrect json structure, !cJSON_IsString(small_thumbnail) || !cJSON_IsString(large_thumbnail) failed\n");
            continue;
        }

        search_data[i].thumbnail_id = i;
        search_data[i].id = id;
        search_data[i].title = title;
        search_data[i].duration = duration;
        search_data[i].type = type;
        search_data[i].small_thumbnail = small_thumbnail;

        i++;
    }

    actual_results = i;

    return true;
}

void
video_click_callback (
  GtkButton* self,
  gpointer user_data
)
{
  if(already_downloading)
  {
    printf("already downloading\n");
    return;
  }

  already_downloading = true;

  gtk_widget_hide(beanify_image);
  gtk_widget_show_all(loading_spinner);
  gtk_spinner_start(GTK_SPINNER(loading_spinner));

  youtube_search_data_struct *search_data = (youtube_search_data_struct *)user_data;

  g_thread_new("download_video", download_video, search_data);

  return;
}

static void duration_changed_cb (GstBus *bus, GstMessage *msg, CustomData *data)
{
    data->duration = GST_CLOCK_TIME_NONE;
}

void download_mp3_callback(GtkButton *self, gpointer user_data)
{
  if (already_downloading)
  {
    printf("already downloading\n");
    return;
  }

  already_downloading = true;

  gtk_widget_hide(beanify_image);
  gtk_widget_show_all(loading_spinner);
  gtk_spinner_start(GTK_SPINNER(loading_spinner));

  youtube_search_data_struct *search_data = (youtube_search_data_struct *)user_data;;

  g_thread_new("download_mp3", download_mp3, search_data);

  return;
}

void *download_mp3(void *data_pointer)
{
  char progress_buffer[512];
  memset(progress_buffer, 0, 512);

  youtube_search_data_struct *search_data = (youtube_search_data_struct *)data_pointer;

  char *url = search_data->id->valuestring;

  char command[512];
  #ifdef _WIN32
  snprintf(command, 512, "yt-dlp --cookies-from-browser chrome --newline -x --audio-format mp3 -o \"%sdownloads\\%%(id)s.%%(ext)s\" -o thumbnail:\"%sthumbnails\\%%(id)s.%%(ext)s\" %s", save_location, save_location, url);  
  #else
  snprintf(command, 512, "yt-dlp --cookies-from-browser chrome --newline -x --audio-format mp3 -o \"%sdownloads/%%(id)s.%%(ext)s\" -o thumbnail:\"%sthumbnails/%%(id)s.%%(ext)s\" %s", save_location, save_location, url);
  #endif

  FILE *pipe_ptr;
  int pclose_ret;

  char *output_location = g_build_filename(save_location, "output.txt", NULL);

  FILE *output = fopen(output_location, "w");

  free(output_location);

  pipe_ptr = popen(command, "r");

  gtk_widget_show_all(progress_info_bar);

  while(fgets(progress_buffer, 512, pipe_ptr))
  {
    //todo: make this if statement update a temporary label in the gui that shows the progress
    if(strstr(progress_buffer, "[download]"))
    {
      char *temp = strdup(progress_buffer);
      g_idle_add(update_progress_label, temp);
    }
    //todo : if some error is encountered, attempt to fix and log output (specifically the cookies from browser error or also any errors where the download could have been interrupted)
    fwrite(progress_buffer, 1, strlen(progress_buffer), output);
  }

  pclose_ret = pclose(pipe_ptr);

  if(pclose_ret == -1)
  {
	printf("some error with pclose");
  }

  fclose(output);

  char *temp = strdup("beanify music player");
  g_idle_add(update_progress_label, temp);

  store_video_data(*search_data);
  store_thumbnail(search_data->thumbnail_id, search_data->title->valuestring);

  g_idle_add(stop_spinner_idle, NULL);
  g_idle_add(hide_progress_bar_idle, NULL);

  already_downloading = false;

  return NULL;
}

void set_save_location(GtkButton *self, CustomData *data)
{
  
  gint res = gtk_dialog_run(GTK_DIALOG(set_location_dialog));

  if (res == GTK_RESPONSE_ACCEPT)
  {
    FILE *fptr = fopen(config_path, "w");
    
    gchar *temp = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(set_location_dialog));

    int save_location_length = strlen(temp);
    save_location = malloc(save_location_length + 2);
    snprintf(save_location, save_location_length + 2, "%s/", temp); // setting a / at the end of the path for convenience
    fwrite(save_location, 1, strlen(save_location), fptr);

    g_free(temp);

    fclose(fptr);
  }

  gtk_widget_hide(set_location_dialog);
}

static void enforce_save_location(CustomData *data) {

    // this function was mostly chatgpt but i removed some of it
    while (!save_location) {
        // Info dialog
        GtkWidget *info_dialog = gtk_message_dialog_new(
            GTK_WINDOW(temp_window),
            GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "Please select a folder where program files will be saved."
        );

        gtk_dialog_run(GTK_DIALOG(info_dialog));
        gtk_widget_destroy(info_dialog);

        set_save_location(NULL, data);

    }
}

void load_playlist_widgets(CustomData *data)
{
	// get the downloaded video/mp3 names

  // resetting all playlist window widgets
	free_playlist_data(data);
  free_history_data(data);

  // declaring / initalizing stuff and getting json into a variable
  cJSON *root, *ptr, *absolute_path, *duration, *title;
  char *download_data_location = g_build_filename(save_location, "download_data.json", NULL);
  char *json_string = json_to_string(download_data_location);
  root = cJSON_Parse(json_string);
  free(json_string);
  if(!root || !root->child || !root->child->child)
  {
    printf("invalid json structure");
    return;
  }

  int i = 0;
  ptr = root->child->child; // setting ptr to what SHOULD be the first item in "downloads" json object

	while (ptr)
	{
    // getting data from the json to use later
    absolute_path = cJSON_GetObjectItemCaseSensitive(ptr, "absolute_path");
    duration = cJSON_GetObjectItemCaseSensitive(ptr, "duration");
    title = cJSON_GetObjectItemCaseSensitive(ptr, "title");
    char *id = ptr->string;

    // setting up all required paths / strings
    char *temp = g_path_get_basename(absolute_path->valuestring);
    strcpy(strrchr(temp, '.'), ".jpg");
    char *thumbnail_path = g_build_filename(save_location, "thumbnails", temp, NULL);

    char *duration_string = seconds_to_time(duration->valueint);
    char *shortened_filename = malloc((sizeof(char) * (3 + max_filename_length)) + 1);
    *stpncpy(shortened_filename, title->valuestring, max_filename_length) = '\0';
    if(strlen(shortened_filename) == max_filename_length && strlen(title->valuestring) != max_filename_length)
    {
      strcat(shortened_filename, "...");      
    }

    // hbox to hold a single thumbnail and a single vbox to its right
    data->download_list_hboxes[i] = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    // vbox to hold the video title / duration labels
    data->download_list_label_vboxes[i] = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    // thumbnail widgets
    data->download_list_pixbufs[i] = gdk_pixbuf_new_from_file_at_scale(thumbnail_path, 70, 70, TRUE, NULL);
    data->download_list_thumbnails[i] = gtk_image_new_from_pixbuf(data->download_list_pixbufs[i]);
    gtk_widget_set_halign(data->download_list_thumbnails[i], GTK_ALIGN_START);
    gtk_widget_set_valign(data->download_list_thumbnails[i], GTK_ALIGN_START);

    // title / duration labels
    data->download_list_title_labels[i] = gtk_label_new(shortened_filename);
    data->download_list_duration_labels[i] = gtk_label_new(duration_string);
    gtk_widget_set_halign(data->download_list_duration_labels[i], GTK_ALIGN_START);
    gtk_widget_set_margin_start(data->download_list_label_vboxes[i], 15);

    // main container button
		data->download_list_buttons[i] = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(data->download_list_buttons[i]), GTK_RELIEF_NONE);
		gtk_widget_set_name(data->download_list_buttons[i], id);
    g_object_set_data_full(G_OBJECT(data->download_list_buttons[i]), "full_title", strdup(title->valuestring), g_free);
    gtk_widget_set_vexpand(data->download_list_buttons[i], FALSE);
    gtk_widget_set_valign(data->download_list_buttons[i], GTK_ALIGN_START);

    // adding widgets to their corresponding parents
    gtk_container_add(GTK_CONTAINER(data->download_list_buttons[i]), data->download_list_hboxes[i]);
    gtk_box_pack_start(GTK_BOX(data->download_list_hboxes[i]), data->download_list_thumbnails[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->download_list_hboxes[i]), data->download_list_label_vboxes[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->download_list_label_vboxes[i]), data->download_list_title_labels[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->download_list_label_vboxes[i]), data->download_list_duration_labels[i], FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(data->playlistResultsFlowBox), data->download_list_buttons[i]);

    // connecting signal/s
		g_signal_connect(G_OBJECT(data->download_list_buttons[i]), "clicked", G_CALLBACK(play_downloaded_video), data);

    // freeing data
    free(temp);
    free(duration_string);
    free(shortened_filename);
    free(thumbnail_path);

    // setting pointer to next item
    i++;
		ptr = ptr->next;
	}

  data->download_count = i;

  // setting up history buffer
  sort_history(save_location); // the history.txt is FIFO so converting to LIFO

  char *sorted_history_path = g_build_filename(save_location, "sorted_history.txt", NULL);

  FILE *sorted_history = fopen(sorted_history_path, "r");
  char buffer[max_history_results][256];

  // setting ptr back to first item, i back to 0
  ptr = root->child->child;
  i = 0;

  // gotta make a loop to create the "history" widgets
  // getting every line / absolute path in sorted_history.txt
  while (fgets(buffer[i], 256, sorted_history) != NULL)
  {
    // removing newline character
    buffer[i][strcspn(buffer[i], "\n")] = '\0';

    // getting other stuff so i can pass it into other functions / widgets
    char *video_id = absolute_path_to_title(buffer[i]);
    char *title = (char *)get_from_json(video_id, "title");
    int duration = *(int *)get_from_json(video_id, "duration");
    char *duration_string = seconds_to_time(duration);
        
    // setting up thumbnail path string
    char *temp = g_path_get_basename(buffer[i]);
    char *thumbnail_to_jpg = strdup(temp);
    strcpy(strrchr(thumbnail_to_jpg, '.'), ".jpg");
    char *thumbnail_path = g_build_filename(save_location, "thumbnails", thumbnail_to_jpg, NULL);
    // shortening the title / adding ellipsis
    char *shortened_filename = malloc((sizeof(char) * (3 + max_filename_length)) + 1);
    *stpncpy(shortened_filename, title, max_filename_length) = '\0';
    if(strlen(shortened_filename) == max_filename_length)
    {
      strcat(shortened_filename, "...");
    }

    // creating widgets and setting properties for each result
    data->history_list_buttons[i] = gtk_button_new();
    gtk_button_set_relief(GTK_BUTTON(data->history_list_buttons[i]), GTK_RELIEF_NONE);
    gtk_widget_set_margin_top(data->history_list_buttons[i], 7);
    gtk_widget_set_name(data->history_list_buttons[i], video_id); // setting name to video_id to use later
    gtk_widget_set_valign(data->history_list_buttons[i], GTK_ALIGN_START);

    data->history_list_pixbufs[i] = gdk_pixbuf_new_from_file_at_scale(thumbnail_path, 70, 70, TRUE, NULL);
    data->history_list_thumbnails[i] = gtk_image_new_from_pixbuf(data->history_list_pixbufs[i]);

    // hbox to hold a single thumbnail and a single vbox to its right
    data->history_list_hboxes[i] = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    // vbox to hold the video title / duration labels
    data->history_list_vboxes[i] = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_margin_start(data->history_list_vboxes[i], 15);

    data->history_list_title_labels[i] = gtk_label_new(shortened_filename);
    data->history_list_duration_labels[i] = gtk_label_new(duration_string);
    gtk_widget_set_halign(data->history_list_duration_labels[i], GTK_ALIGN_START);

    // connecting buttons
    g_signal_connect(G_OBJECT(data->history_list_buttons[i]), "clicked", G_CALLBACK(play_downloaded_video), data);

    // adding widgets to their respective parents
    gtk_container_add(GTK_CONTAINER(data->history_list_buttons[i]), data->history_list_hboxes[i]);

    gtk_container_add(GTK_CONTAINER(data->historyListFlowBox), data->history_list_buttons[i]);
    gtk_box_pack_start(GTK_BOX(data->history_list_hboxes[i]), data->history_list_thumbnails[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->history_list_hboxes[i]), data->history_list_vboxes[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->history_list_vboxes[i]), data->history_list_title_labels[i], FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(data->history_list_vboxes[i]), data->history_list_duration_labels[i], FALSE, FALSE, 0);

    // freeing data
    free(thumbnail_to_jpg);
    free(shortened_filename);
    free(temp);
    free(title);
    free(video_id);
    free(duration_string);
    free(thumbnail_path);
    i++;
  }

  // freeing data
  free(download_data_location);
  fclose(sorted_history);
  cJSON_Delete(root);
}

void play_downloaded_video(GtkButton *self, void *user_data)
{
	CustomData *data = (CustomData *)user_data;

  // setting state to "READY" so i can set the playbin to a new uri
	stop_cb(NULL, data);

  // some stuff chatgpt suggested to fix the slider not having the correct range / duration when videos change
  gst_element_set_state (data->playbin, GST_STATE_NULL);
  gst_element_get_state (data->playbin, NULL, NULL, GST_CLOCK_TIME_NONE);
  data->duration = GST_CLOCK_TIME_NONE;
  gtk_range_set_value(GTK_RANGE(data->slider), 0);

  // getting required fields / strings to use later
	char *video_id = (char *)gtk_widget_get_name(GTK_WIDGET(self));
  char *filename = scan_downloads_for_title(video_id);

  // fgets() reads lines from files so i have to add a newline here so i can get the data correctly later
  char new_entry[1024];
  snprintf(new_entry, 1024, "%s\n", filename);

  //updating history.txt
  remove_history_duplicates(save_location, new_entry);

  // converting the filename to uri so it works in the playbin
  gchar *full_uri = g_filename_to_uri(filename, NULL, NULL);

  // updating playbin
	g_object_set (data->playbin, "uri", full_uri, NULL);

  // freeing data
  g_free(full_uri);
  free(filename);

	play_cb(NULL, data);

  // switching windows
	gtk_widget_hide(data->current_window);
	gtk_widget_show_all(data->main_content);
	data->current_window = data->main_content;

	return;
}

void free_history_data(CustomData *data)
{
  // this function was made by chatgpt, apparently i couldn't delete the vboxes attached to the flowbox and had to do this instead or something like that
  
  GList *children, *iter;

  children = gtk_container_get_children(GTK_CONTAINER(data->historyListFlowBox));

  for (iter = children; iter != NULL; iter = g_list_next(iter))
  {
      gtk_widget_destroy(GTK_WIDGET(iter->data));
  }

  g_list_free(children);

  return;
}

gboolean update_progress_label(gpointer user_data)
{
  char *label_text = (char *)user_data;
  label_text[strcspn(label_text, "\n")] = '\0';
  gtk_label_set_label(GTK_LABEL(progress_label), label_text);
  free(label_text);
  return G_SOURCE_REMOVE;
}