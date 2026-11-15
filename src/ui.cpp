/*
	(C)Copyright 2025-2026 Hika h1ka.net 
	   This file is part of Aoide.

    Aoide is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

    Aoide is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

    You should have received a copy of the GNU General Public License along with Aoide. If not, see <https://www.gnu.org/licenses/>. 
  */


#include "../includes/queue.hpp"
#include "../includes/input.hpp"
#include "../includes/ui.hpp"
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_timer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_image/SDL_image.h>
#include <memory>
#include <string>
#include <stdlib.h>
#include <sys/stat.h>
#include <vector>
#include <optional>
#include <random>
#include <algorithm>

#include <iostream>

UI::UI(std::vector<Music> &MusicList) : Rend(MusicList)
{
	Object.push_back(MenuItem("Artists", LIST_ARTISTS));
	Object.push_back(MenuItem("Albums", LIST_ALBUMS));
	Object.push_back(MenuItem("Songs", LIST_TITLES));
	Object.push_back(MenuItem("Exit", EXIT));
	S = std::make_unique<ScrollState>(0, 0, Object.size());
	HOQS = std::make_unique<ScrollState>(0, 0, 2);
	P = nullptr;

	
	ControlMode = false;
	HistoryOrQueueMode = 0;

	MList = MusicList;
	Rendering = false;
	return;
}

int UI::Process(void)
{
	ProcessKey();	
	List.Process();
	Render();
	return Inp.GetHoldStatus();
}


int UI::ProcessKey(void)
{
	KEY Ktmp = Inp.ProcessKey();
	if(Ktmp == NO_INPUT)
	{
		return 0;
	}
	if(ControlMode)
	{	
		if(HistoryOrQueueMode == 0)
		{
			if(Ktmp == ENTER)
			{
				List.Play();
			}
			if(Ktmp == RIGHT)
			{
				List.PlayNext();
			}
			if(Ktmp == LEFT)
			{
				List.PlayPrev();
			}
			if(Ktmp == UP)
			{
				HOQS->GoBegin(List.GetHistory().size() + 2);
				HOQS->ScrollDown(List.GetHistory().size() + 2);
				HistoryOrQueueMode = HISTORY_MODE;
				
			}
			if(Ktmp == DOWN)
			{
				HOQS->GoBegin(List.GetPlaybackQueue().size() + 2);
				HistoryOrQueueMode = PLAYBACKQUEUE_MODE;
			}
		}else
		{
			int Length = 0;
			if(HistoryOrQueueMode == 1)
			{
				Length = List.GetHistory().size() + 2;
			}else
			{
				Length = List.GetPlaybackQueue().size() + 2;
			}
			if(Ktmp == UP)
			{
				HOQS->ScrollDown(Length);
				
			}
			if(Ktmp == DOWN)
			{
				HOQS->ScrollUp(Length);
			}
			if(Ktmp == LEFT)
			{
				HistoryOrQueueMode = 0;
			}
			if(Ktmp == ENTER)
			{
				ProcessChoice(true);
			}

		}
	}
	else
	{
		if(Ktmp == ENTER)
		{
			ProcessChoice(true);
		}
		if(Ktmp == LEFT)
		{
			S->GoBegin(Object.size());
		}
		if(Ktmp == UP)
		{
			S->ScrollDown(Object.size());
		}
		if(Ktmp == DOWN)
		{
			S->ScrollUp(Object.size());
		}
		if(Ktmp == RIGHT)
		{
			ControlMode = !ControlMode;
		}
		
	}
	if(Ktmp == PLAY_BACK)	
	{
		List.PlayPrev();
	}
	if(Ktmp == PLAY_FORWARD)	
	{
		List.PlayNext();
	}
	if(Ktmp == PAUSE_PLAY)
	{
			List.Play();
	}
	if(Ktmp == SPACE)
	{
		ControlMode = !ControlMode;
		HistoryOrQueueMode = 0;
	}

	
	return 0;
}


int UI::ProcessChoice(bool End)
{
	if(ControlMode == true && HistoryOrQueueMode != 0)
	{
		int CurrentLine = HOQS->GetCurrentLine();
		std::cout << CurrentLine << std::endl;	
		std::cout << MenuMusicList.size() << std::endl;	
		if(MenuMusicList[CurrentLine].GetEvent() == ERASE_ALL)
		{
			if(HistoryOrQueueMode == HISTORY_MODE)
			{
				
			}

		}
		if(MenuMusicList[CurrentLine].GetEvent() == BACK)
		{
			HistoryOrQueueMode = 0;
		}
		return 0;
	}
	int CurrentLine = S->GetCurrentLine();
	if(Object[CurrentLine].GetEvent() == BACK)
	{
		if(ObjectBuf.size() != 0)
		{
			Object = ObjectBuf[ObjectBuf.size() - 1];
			S = std::make_unique<ScrollState>(PrevScroll[PrevScroll.size() - 1], PrevChoosingLine[PrevChoosingLine.size() - 1], Object.size());
			PrevScroll.pop_back();
			PrevChoosingLine.pop_back();	
			ObjectBuf.pop_back();
		}
		return 0;
	}
	if(Object[CurrentLine].GetEvent() == LIST_ARTISTS)
	{
		ListItem(GetSortedArtists(MList), LIST_ARTISTS, LIST_ALBUMS);
		return 0;
	}
	if(Object[CurrentLine].GetEvent() == LIST_ALBUMS)
	{
		ChoosingArtist = Object[CurrentLine].GetArtist();
		ListItem(GetSortedAlbums(MList, Object[CurrentLine].GetArtist()), LIST_ALBUMS, LIST_TITLES_BY_TRACKNUM);
		return 0;
	}

	if(Object[CurrentLine].GetEvent() == LIST_TITLES_BY_TRACKNUM)
	{
		if(ChoosingArtist != "")
		{
			ChoosingArtist = Object[CurrentLine].GetArtist();
		}
		ListItem(GetSortedTrackNum(MList, ChoosingArtist, Object[CurrentLine].GetAlbum()), LIST_TITLES_BY_TRACKNUM, PLAY_MUSIC);
		ChoosingArtist = "";
		return 0;
	}

	if(Object[CurrentLine].GetEvent() == LIST_TITLES)
	{
		ListItem(GetSortedTitles(MList, Object[CurrentLine].GetArtist(), Object[CurrentLine].GetAlbum()), LIST_TITLES, PLAY_MUSIC);
		return 0;
	}
	if(Object[CurrentLine].GetEvent() == PLAY_ALL)
	{

		int n = 0;
		for(int i = 0; i < Object.size();i++)
		{
			n = Object.size() - i - 1;
			if(End)
			{
				if(!Object[i].GetPath().empty())
				{
						List.PushQueue(Music(Object[i].GetPath(), Object[i].GetArtist(), Object[i].GetAlbum(), Object[i].GetTitle(), 0, Object[i].GetArtworkPath()));
				}

			}
			else
			{
				if(!Object[n].GetPath().empty())
				{
						List.InsertQueue(Music(Object[n].GetPath(), Object[n].GetArtist(), Object[n].GetAlbum(), Object[n].GetTitle(), 0, Object[n].GetArtworkPath()));
				}
			}
		}
		if(!End)
		{
			List.PlayNext();
		}
		return 0;
	}

	if(Object[CurrentLine].GetEvent() == SHUFFLE_PLAY)
	{
		std::vector<Music> Tmp;
		int n = 0;
		for(int i = 0; i < Object.size();i++)
		{
			if(!Object[i].GetPath().empty())
			{
				Tmp.push_back(Music(Object[i].GetPath(), Object[i].GetArtist(), Object[i].GetAlbum(), Object[i].GetTitle(), 0, Object[i].GetArtworkPath()));
			}
		}
		ShuffleTitles(Tmp);
		
		for(int i = 0; i < Tmp.size();i++)
		{
			n = Tmp.size() - i - 1;
			if(End)
			{
				if(!Tmp[i].GetPath().empty())
				{
						List.PushQueue(Tmp[i]);
				}

			}
			else
			{
				if(!Tmp[n].GetPath().empty())
				{
						List.InsertQueue(Tmp[n]);
				}
			}
		}
		if(!End)
		{
			List.PlayNext();
		}
		return 0;
	}

	if(Object[CurrentLine].GetEvent() == PLAY_MUSIC)
	{
		if(End)
		{
			List.PushQueue(Music(Object[CurrentLine].GetPath(), Object[CurrentLine].GetArtist(), Object[CurrentLine].GetAlbum(), Object[CurrentLine].GetTitle(), 0, Object[CurrentLine].GetArtworkPath()));
		}
		else
		{
			List.InsertQueue(Music(Object[CurrentLine].GetPath(), Object[CurrentLine].GetArtist(), Object[CurrentLine].GetAlbum(), Object[CurrentLine].GetTitle(), 0, Object[CurrentLine].GetArtworkPath()));
//			List.PlayNext();
		}
		return 0;
	}

	if(Object[CurrentLine].GetEvent() == EXIT)
	{
		exit(0);
	}
	return 0;
}
int UI::ListItem(std::vector<Music> M, EVENT E, EVENT SetE)
{
	ObjectBuf.push_back(Object);
	PrevScroll.push_back(S->GetScroll());
	PrevChoosingLine.push_back(S->GetChoosingLine());
	
	Object.clear();
	std::vector<MenuItem> TmpMenu;
	if(E == LIST_TITLES)
	{
		TmpMenu.push_back(MenuItem("< Back", BACK));
		TmpMenu.push_back(MenuItem("Shuffle", SHUFFLE_PLAY));	
		TmpMenu.push_back(MenuItem("Play All", PLAY_ALL));

		std::string Title;
		for(int i = 0; i < M.size(); i++)
		{
			std::string Title = " " + M[i].GetTitle();
			TmpMenu.push_back(MenuItem(Title, SetE, M[i]));
		}	
		S = std::make_unique<ScrollState>(0, 2, TmpMenu.size());
	}
	if(E == LIST_ALBUMS)
	{
		TmpMenu.push_back(MenuItem("< Back", BACK));
		for(int i = 0; i < M.size(); i++)
		{
			std::string Tmp = " " + M[i].GetAlbum();
			TmpMenu.push_back(MenuItem(Tmp.c_str(), SetE, M[i]));
		}	
		S = std::make_unique<ScrollState>(0, 1, TmpMenu.size());
	}
	if(E == LIST_ARTISTS)
	{
		TmpMenu.push_back(MenuItem("< Back", BACK));
		for(int i = 0; i < M.size(); i++)
		{
			std::string Tmp = " " + M[i].GetArtist();
			TmpMenu.push_back(MenuItem(Tmp.c_str(), SetE, M[i]));
		}	
		S = std::make_unique<ScrollState>(0, 1, TmpMenu.size());
	}
	if(E == LIST_TITLES_BY_TRACKNUM)
	{
		TmpMenu.push_back(MenuItem("< Back", BACK));
		TmpMenu.push_back(MenuItem("Shuffle", SHUFFLE_PLAY));
		TmpMenu.push_back(MenuItem("Play All", PLAY_ALL));
	
		std::string Title;
		for(int i = 0; i < M.size(); i++)
		{
			std::string Tmp = std::to_string(M[i].GetTrackNum()) + " ";
			if(Tmp.size() == 2)
			{
				Tmp += " ";
			}
			Title = Tmp + M[i].GetTitle();
			TmpMenu.push_back(MenuItem(Title, SetE, M[i]));
		}	
		S = std::make_unique<ScrollState>(0, 2, TmpMenu.size());
	}
	Object = TmpMenu;

	

	return 0;
}

int UI::ShuffleTitles(std::vector<Music> &ArgMusic)
{
	std::random_device Rd;
	std::default_random_engine Engine(Rd());
	std::shuffle(ArgMusic.begin(), ArgMusic.end(), Engine);
	return 0;
}
int UI::Render(void)
{
	CleanWindow();
	if(ControlMode == true)
	{
		if(HistoryOrQueueMode == 0)
		{
			Rend.DrawController(List);
		}else
		{
			if(HistoryOrQueueMode == HISTORY_MODE)
			{
				if(MenuMusicList.size() > 0)
				{
					if(MenuMusicList[MenuMusicList.size() - 1].GetPath() != List.GetPlayingMusic().GetPath())
					{
						MenuMusicList = ConvertMusicListToMenu(List.GetHistory());
					}
				}else
				{
					MenuMusicList = ConvertMusicListToMenu(List.GetHistory());
				}
				std::vector<MenuItem>Tmp = MenuMusicList;
				Tmp.push_back(MenuItem("Erase All", ERASE_ALL));
				Tmp.push_back(MenuItem("< Back", BACK));
				Rend.DrawMenu(HOQS->GetChoosingLine(), HOQS->GetScroll(), Tmp);
			}else
			{
				if(MenuMusicList.size() > 0)
				{
					if(MenuMusicList[MenuMusicList.size() - 1].GetPath() != List.GetPlayingMusic().GetPath())
					{
						MenuMusicList = ConvertMusicListToMenu(List.GetPlaybackQueue());
					}
				}else
				{
					MenuMusicList = ConvertMusicListToMenu(List.GetPlaybackQueue());
				}

				std::vector<MenuItem>Tmp = MenuMusicList;
				Tmp.insert(Tmp.begin(), MenuItem("Erase All", ERASE_ALL));
				Tmp.insert(Tmp.begin(), MenuItem("< Back", BACK));
				Rend.DrawMenu(HOQS->GetChoosingLine(), HOQS->GetScroll(), Tmp);
			}
		}
			
	}else
	{
		Rend.DrawMenu(S->GetChoosingLine(), S->GetScroll(), Object);
	}
		
	return 0;
}
PlaybackQueue& UI::GetQueue(void)
{
	return List;
}

std::vector<MenuItem> ConvertMusicListToMenu(std::vector<Music> & ArgMusic)//DrawMenuでキューと履歴を表示するためにMusicのベクター型をMenuItemのベクター型へ変換
{
	std::vector<MenuItem> Tmp;
	for(int i = 0; i < ArgMusic.size(); i++)
	{
		std::string TmpStr = std::to_string(i + 1) + " " + ArgMusic[i].GetTitle();
		Tmp.push_back(MenuItem(TmpStr, PLAY_MUSIC, Music("", "", "", "", i + 1)));//トラック番号の場所にキュー・履歴の番号が入る
	}
	return Tmp;
}
