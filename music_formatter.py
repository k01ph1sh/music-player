#!/usr/bin/env python3
# above insures the program runs properly regardless of your environment

from pathlib import Path

#replace with whatever the path to your personal SD card is
MUSIC_FOLDER_PATH = Path("/media/k01/USB STICK")

#arbitrary, however do not make it something that could feasibly end a song name as with will break the AMP or cause the misnaming of songs
IDNENTIFIER_SUFFIX = "--x"



def list_folders_in_directory(music_folder: Path) -> list:
    song_folder_list = []
    for song_folder in music_folder.iterdir():
        if song_folder.is_dir() and  song_folder.name.lower() != "mp3":
            song_folder_list.append(song_folder)
    return song_folder_list

def get_song_previously_renamed(song_name: str) -> bool:
    return song_name.endswith(IDNENTIFIER_SUFFIX)

def song_rename(song_folder_list: list) -> None:
    for song_folder in song_folder_list:
        prefix_number = 1
        for song_path in sorted(song_folder.iterdir(), key=lambda p: p.name.lower()):

            #assigns a 3-digit prefix to the song name as specified on DFRobot's website
            song_prefix = f"{prefix_number:03d}"
            song_name = song_path.stem

            #if song has already been renamed, the program just replaces the first 3 characters
            if get_song_previously_renamed(song_name):
                song_name = f"{songPrefix} {song_name[3:]}"
                new_song_name = song_path.with_stem(song_name)
                song_path.rename(new_song_name)
            #if not appends the current prefix to the song name and adds suffix for future reference
            else:
                new_song_name = song_path.with_stem(f"{songPrefix} {song_name}{IDNENTIFIER_SUFFIX}")
                song_path.rename(new_song_name)
            prefix_number+=1

song_folder_list = list_folders_in_directory(MUSIC_FOLDER_PATH)
song_rename(song_folder_list)
