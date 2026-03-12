#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cJSON.h"
#include <unistd.h>
#include <gtk/gtk.h>

#define max_results 5
#define max_download_results 150
#define max_history_results 150

char *temp = "/home/thinkpad/Downloads/coding/gtk_projects/spotify_clone/programdata/download_data.json";

char *save_location = NULL;
char *config_path;
char *ext_list[] = {".mp4", ".mkv", ".webm", ".mp3", ".avi"};

typedef struct youtube_search_data_struct
{
    int thumbnail_id;
    cJSON *title;
    cJSON *small_thumbnail;
    cJSON *id;
    cJSON *type;
    cJSON *duration;
} youtube_search_data_struct;

youtube_search_data_struct search_data[max_results];

char *get_filename(char *string);
void sort_history(char *filename);
void remove_history_duplicates(char *path, char *new_entry);
char *seconds_to_time(int total_seconds);
unsigned long hash(char *string);
void store_thumbnail(int jpeg_id, char *video_title);
char *json_to_string(char *filename);
char *scan_downloads_for_title(char *video_title);
char *get_duration_from_title(char *video_title);
char *get_video_id_from_title(char *video_title);

char *get_filename(char *string)
{
    // first find the last '/' in the string
    return g_path_get_basename(string);
}

void remove_history_duplicates(char *path, char *new_entry)
{
    char *history_text_file_path = malloc((sizeof(char) * (strlen(path) + strlen("history.txt"))) + 1);
    history_text_file_path[0] = '\0';
    strcat(history_text_file_path, path);
    strcat(history_text_file_path, "history.txt");


    FILE *before = fopen(history_text_file_path, "r");

    if (!before)
    {
        printf("could not open file\n");
        return;
    }

    char buffer[max_history_results][256];

    int i = 0;

    while (fgets(buffer[i], 256, before) != NULL)
    {
        i++;
    }

    char updated_buffer[max_history_results][256];

    int h = 0;

    for (int j = 0; j < i; j++)
    {
        if (strcmp(new_entry, buffer[j]) != 0)
        {
            // so i want to check if there is a duplicate in the history file, if there is ive gotta skip it
            strcpy(updated_buffer[h], buffer[j]);
            h++;
        }   
    }

    FILE *after = fopen(history_text_file_path, "w");

    for (i = 0; i < h; i++)
    {
        fwrite(updated_buffer[i], 1, strlen(updated_buffer[i]), after);
    }

    fwrite(new_entry, 1, strlen(new_entry), after);
    
    fclose(after);
    fclose(before);
}

void sort_history(char *path)
{

    char *history_text_file_path = malloc((sizeof(char) * (strlen(path) + strlen("history.txt"))) + 1);
    history_text_file_path[0] = '\0';
    strcat(history_text_file_path, path);
    strcat(history_text_file_path, "history.txt");

    FILE *before = fopen(history_text_file_path, "r");

    if (!before)
    {
        printf("file could not be opened\n");
        return;
    }

    char buffer[max_history_results][256];

    int i = 0;

    while (fgets(buffer[i], 256, before) != NULL)
    {
        i++;
    }

    fclose(before);


    char *sorted_history_path = malloc((sizeof(char) * (strlen(path) + strlen("sorted_history.txt"))) + 1);
    sorted_history_path[0] = '\0';
    strcat(sorted_history_path, path);
    strcat(sorted_history_path, "sorted_history.txt");

    FILE *after = fopen(sorted_history_path, "w");

    if (!after)
    {
        printf("file could not be opened\n");
        return;
    }
    
    i--;

    for ( ; i >= 0; i--)
    {
        fwrite(buffer[i], sizeof(char), strlen(buffer[i]), after);
    }

    fclose(after);

    free(history_text_file_path);
    free(sorted_history_path);

    return;
}

unsigned long hash(char *string)
{
    unsigned long hash_value = 0;

    // todo : hash string

    return hash_value;
}

void store_thumbnail(int jpeg_id, char *video_title)
{
    // transfers x.jpeg to an actual filename

    char filename[512];
    snprintf(filename, 512, "%s%d.jpeg", save_location, jpeg_id);

    FILE *temp_thumbnail = fopen(filename, "r");

    char perm_filename[512];
    snprintf(perm_filename, 512, "%sthumbnails/%s.jpg", save_location, video_title);

    FILE *stored_thumbnail = fopen(perm_filename, "w");

    unsigned long size = 0;
    fseek(temp_thumbnail, 0, SEEK_END);
    size = ftell(temp_thumbnail);
    rewind(temp_thumbnail);

    char buffer[size];
    fread(buffer, 1, size, temp_thumbnail);

    fwrite(buffer, 1, size, stored_thumbnail);

    fclose(stored_thumbnail);
    fclose(temp_thumbnail);

    return;
}

void store_video_data(youtube_search_data_struct search_data)
{
    char json_location[512];
    snprintf(json_location, 512, "%sdownload_data.json", save_location);

    // if the json has not already been made, have to mkae it
    FILE *json_file;
    cJSON *root = NULL;
    cJSON *downloads = NULL;

    json_file = fopen(json_location, "r");
    if (json_file)
    {   
        // getting json into a variable
        fseek(json_file, 0, SEEK_END);
        unsigned long size = ftell(json_file);
        rewind(json_file);

        char *buffer = malloc(size + 1);
        buffer[size] = '\0';
        fread(buffer, 1, size, json_file);

        root = cJSON_Parse(buffer);
        free(buffer);
    }

    if (!root)
    {
        root = cJSON_CreateObject();
        cJSON_AddItemToObject(root, "downloads", cJSON_CreateObject());
    }

    downloads = cJSON_GetObjectItem(root, "downloads");

    cJSON *already_exists = cJSON_GetObjectItemCaseSensitive(downloads, search_data.id->valuestring);

    if(already_exists)
    {   
        printf("entry already exists!!\n");
        return;
    }

    cJSON *new_entry = cJSON_CreateObject();

    char *absolute_path = scan_downloads_for_title(search_data.id->valuestring);
    if(!absolute_path)
    {
        printf("could not find absolute path for title : %s\n", search_data.id->valuestring);
        return;
    }


    cJSON_AddStringToObject(new_entry, "title", search_data.title->valuestring);
    cJSON_AddStringToObject(new_entry, "type", search_data.type->valuestring);
    cJSON_AddStringToObject(new_entry, "small_thumbnail", search_data.small_thumbnail->valuestring);
    cJSON_AddStringToObject(new_entry, "absolute_path", absolute_path);
    cJSON_AddNumberToObject(new_entry, "duration", search_data.duration->valueint);
    cJSON_AddItemToObject(downloads, search_data.id->valuestring, new_entry);

    char *json_string = cJSON_Print(root);
    json_file = fopen(json_location, "w");
    fwrite(json_string, 1, strlen(json_string), json_file);

    free(absolute_path);
    cJSON_Delete(root);
    fclose(json_file);
    free(json_string);

    return;
}


void *get_from_json(char *video_id, char *field)
{
    void *return_pointer = NULL;

    cJSON *json, *video_data, *item;

    char download_data_location[512];
    snprintf(download_data_location, 512, "%sdownload_data.json", save_location);

    // determine what type of data is being stored and act accordingly

    char *json_string = json_to_string(download_data_location);

    json = cJSON_Parse(json_string);

    free(json_string);

    if(!json->child)
    {
        printf("json structure incorrect\n");
        return NULL;
    }

    json = json->child;

    video_data = cJSON_GetObjectItemCaseSensitive(json, video_id);

    if(!cJSON_IsObject(video_data))
    {
        printf("incorrect json structure OR video id could not be found in list");
        return NULL;
    }

    item = cJSON_GetObjectItemCaseSensitive(video_data, field);

    if (!cJSON_IsString(item) && !cJSON_IsNumber(item))
    {
        printf("json_structure inccorect or invalid field provided\n");
        return NULL;
    }

    if (cJSON_IsString(item))
    {
        return_pointer = malloc(strlen(item->valuestring) + 1);
        strcpy((char *)return_pointer, item->valuestring);
    }
    else if (cJSON_IsNumber(item))
    {
        return_pointer = malloc(sizeof(long));
        *(int *)return_pointer = item->valueint;
    }

    cJSON_Delete(json);

    return return_pointer;
}

char *json_to_string(char *filename)
{

  // WARNING!!! this function does not call free()

  // not sure how cJson works with parsing files so imma try and convert the file into a gigantic fucken string

  /*char *full_path = malloc((sizeof(char) * (strlen(save_location) + strlen(filename))) + 1);

  full_path[0] = '\0';

  strcat(full_path, save_location);
  strcat(full_path, filename);*/

  FILE *json = fopen(filename, "r");

  if(!json)
  {
    printf("could not open file\n");
    return NULL;
  }

  // getting filesize and making a string to store the json data in

  fseek(json, 0, SEEK_END);

  unsigned int filesize = ftell(json);

  rewind(json);

  char *json_string = malloc(sizeof(char) * (filesize + 1));

  json_string[filesize] = '\0';

  fread(json_string, 1, filesize, json);

  fclose(json);

  return json_string;
}

char *seconds_to_time(int total_seconds)
{
    // this function does not call free();
    int seconds = total_seconds % 60;
    int minutes = total_seconds / 60;
    int hours = total_seconds / 3600;
    char *time_string = malloc(64);
    snprintf(time_string, 50, "%02d:%02d:%02d", hours, minutes, seconds);

    return time_string;
}

char *get_duration_from_title(char *video_title)
{
    // this function does not call free()
    char download_data_location[512];
    snprintf(download_data_location, 512, "%sdownload_data.json", save_location);

    char *json_string = json_to_string(download_data_location);

    cJSON *root = cJSON_Parse(json_string);

    if (!root || !root->child || !root->child->child)
    {
        printf("could not parse json string (json may not even exist) or no root object in json yet\n");
        return NULL;
    }

    cJSON *ptr = root->child->child;

    while (ptr)
    {
        cJSON *title = cJSON_GetObjectItemCaseSensitive(ptr, "title");
        cJSON *duration = cJSON_GetObjectItemCaseSensitive(ptr, "duration");
        if (!cJSON_IsString(title) || !cJSON_IsNumber(duration))
        {
            printf("title is not a string or duration not a number, invalid json structure\n");
            return NULL;
        }
        if (strcmp(title->valuestring, video_title) == 0)
        {
            char *return_string = seconds_to_time(duration->valueint);
            return return_string;
        }
        ptr = ptr->next;
    }

    return NULL;
}

char *get_video_id_from_title(char *video_title)
{
    // this function does not call free()
    char download_data_location[512];
    snprintf(download_data_location, 512, "%sdownload_data.json", save_location);

    char *json_string = json_to_string(download_data_location);

    cJSON *root = cJSON_Parse(json_string);

    if (!root || !root->child || !root->child->child)
    {
        printf("could not parse json string (json may not even exist) or no root object in json yet\n");
        return NULL;
    }

    cJSON *ptr = root->child->child;

    while (ptr)
    {
        cJSON *title = cJSON_GetObjectItemCaseSensitive(ptr, "title");
        if (!cJSON_IsString(title))
        {
            printf("title is not a string, invalid json structure\n");
            return NULL;
        }
        if (strcmp(title->valuestring, video_title) == 0)
        {
            char *return_string = strdup(ptr->string);
            return return_string;
        }
        ptr = ptr->next;
    }

    return NULL;
}

char *absolute_path_to_title(char *path)
{
    // this function does not call free
    char *filename = get_filename(path);
    strcpy(strrchr(filename, '.'), "\0");
    return filename;
}

char *scan_downloads_for_title(char *video_title)
{
    // this function does not call free()
    size_t ext_count = sizeof(ext_list) / sizeof(ext_list[0]);

    char *path = malloc(512);

    for (int i = 0; i < ext_count; i++)
    {
        snprintf(path, 512, "%sdownloads/%s%s", save_location, video_title, ext_list[i]);
        if (access(path, F_OK) != F_OK)
        {
            continue;
        }
        return path;
    }

    return NULL;
}