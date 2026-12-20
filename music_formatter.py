#!/usr/bin/env python3

from pathlib import Path

musicFolderPath = Path("/media/k01/USB STICK")
identifierSuffix = "--x"


def listFoldersInDirectory(musicFolder):
    songFolderList = []
    for songFolder in musicFolder.iterdir():
        if songFolder.is_dir() and  songFolder.name.lower() != "mp3":
            songFolderList.append(songFolder)
    return songFolderList

def getSongPreviouslyRenamed(songName):
    return songName.endswith(identifierSuffix)

def songRename(songFolderList):
    for songFolder in songFolderList:
        prefixNumber = 1
        for songPath in sorted(songFolder.iterdir(), key=lambda p: p.name.lower()):
            songPrefix = f"{prefixNumber:03d}"
            songName = songPath.stem
            if getSongPreviouslyRenamed(songName):
                songName = f"{songPrefix} {songName[3:]}"
                newSongName = songPath.with_stem(songName)
                songPath.rename(newSongName)
            else:
                newSongName = songPath.with_stem(f"{songPrefix} {songName}{identifierSuffix}")
                songPath.rename(newSongName)
            prefixNumber+=1

songFolderList = listFoldersInDirectory(musicFolderPath)
songRename(songFolderList)
