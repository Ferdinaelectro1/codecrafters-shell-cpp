#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <dirent.h>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>

const std::string integre_cmds[] = {
  "echo","exit","type"
};

bool isIntegreCmd(const std::string& cmd)
{
  for(std::string integre_cmd : integre_cmds)
  {
    if(integre_cmd == cmd)
       return true;
  }
  return false;
}

bool findFileInDir(const std::string& file_name,const std::string& dir_name)
{
  DIR *d;
  struct dirent *dir;
  d = opendir(dir_name.c_str());
  if(d)
  {
    while ((dir = readdir(d)) != NULL)
    {
      if(file_name == dir->d_name)
      {
        std::string fullPath =  dir_name+"/"+file_name;
        if(access(fullPath.c_str(),X_OK) == 0) //si c'est un executable
        {
           closedir(d);//fermer le dossier 
           return true;
        }
      }
    }
  }
  return false;
}

std::vector<std::string> getPathDirectories(const std::string& path)
{
   std::vector<std::string> pathDirs;
   size_t pos, begin = 0;
   do
   {
      pos = path.find(':',begin);
      pathDirs.push_back(path.substr(begin,pos - begin));
      begin = pos + 1;
   } while (pos != std::string::npos);
   return pathDirs;
}

//usr/bin:/usr/local/bin"

int main(int argc, char *argv[]) {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true)
  {
    // Uncomment this block to pass the first stage
    std::cout << "$ ";
    std::string input;
    std::getline(std::cin, input);
    if(input == "exit")
      break;

    size_t pos,begin = 0;
    std::vector<std::string> words;

    pos = input.find(' ',begin);
    words.push_back(input.substr(begin,pos - begin));
    words.push_back(input.substr(pos + 1, input.size() - begin)); //pos + 1 , ignore l'espace
    
    if(!words.empty())
    {
      if(words[0] == "echo")
      {
        std::cout << words[1] << std::endl;
      }
      else if(words[0] == "type")
      {
         if(isIntegreCmd(words[1]))
         {
            std::cout << words[1] << " is a shell builtin" << std::endl;
         }
         else
         {
            bool foundCmd = false;
            const char* chemin = std::getenv("PATH");
            std::vector<std::string> pathDirs = getPathDirectories(chemin); //on recupère tout les chemins
            for(std::string pathDir : pathDirs) //on parcours chaque dossier que notre path nous a montré
            {
               if(findFileInDir(words[1],pathDir))//cherche le fichier dans le dossier spécifié
               {
                  std::cout << words[1] << " is "<< pathDir<<"/"<<words[1]<< std::endl;
                  foundCmd = true;
                  break;
               }   
            }
            if(!foundCmd) // si on a pas trouvé le fichier
               std::cout << words[1] << ": not found" << std::endl;
         }
      }
      else
      {
        std::cout << input << ": command not found" << std::endl;
      }
    }
    else
      std::cout << input << ": command not found" << std::endl;
  }
  return 0;
}
