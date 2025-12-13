#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <dirent.h>
#include <cstdlib>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <limits>
#include <filesystem>

namespace fs = std::filesystem;

const std::string integre_cmds[] = {
  "echo","exit","type","pwd","cd"
};

const char echapChar[] = {
  '"','\\'
};

bool isReEchapChar(char ch)
{
  for (char c : echapChar)
  {
    if(c == ch)
     return true;
  }
  return false;
}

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

bool findCustomCmd(const std::string& cmd_name,std::string& pathDirWhereisFound)
{
  const char* chemin = std::getenv("PATH");
  std::vector<std::string> pathDirs = getPathDirectories(chemin); //on recupère tout les chemins
  for(std::string pathDir : pathDirs) //on parcours chaque dossier que notre path nous a montré
  {
      if(findFileInDir(cmd_name,pathDir))//cherche le fichier dans le dossier spécifié
      {
        pathDirWhereisFound = pathDir;
        return true;
      }   
  }
  return false;
}

bool findCustomCmdWithNoPath(const std::string& cmd_name)
{
  std::string path;
  return findCustomCmd(cmd_name,path);
}

std::string extractChaine(const std::string& chaine,const size_t beg = 0)
{
    size_t pos1, pos2, begin = beg;
    pos1 = chaine.find('\'',begin);
    pos2 = chaine.find('\'',pos1 + 1);
    std::string content = chaine.substr(pos1 + 1,pos2 -1);
    return content;
}

std::vector<std::string> getEchoElements(const std::string& echoChaine)
{
  std::vector<std::string> args;
  bool is_quotes = false;
  bool is_double_quotes = false;
  bool isEchapChar = false;
  std::string currentString;
  for(char c : echoChaine)
  {
    /**
     * Si on est dans une double cote ou dans une  simple des \ backslaths , n'ont pas d'importance
     */
    if(!is_quotes && !is_double_quotes) {
      if(c == '\\')//si c'est un caractère d'echapement
      {
        isEchapChar = true;
        continue;
      }
      /**
       * Si c'est un caractère d'echapement , on l'ajoute systématiquement
       * et on ignore la suite il est juste traité comme un simple caradtère
       */
      if(isEchapChar) {
        currentString += c;
        isEchapChar = false;
        continue;
      }
    }
    else if(is_double_quotes)
    {
      if(isEchapChar && isReEchapChar(c))
      {
        currentString += c;
        isEchapChar = false;
        continue;
      }
      if(c == '\\')
      {
        isEchapChar = true;
        continue;
      }
    }

    if(c == '"')
    {
      if(!is_quotes) //si on etait dans le pas dans le simple cote
      {
        is_double_quotes = !is_double_quotes;
        continue;
      }
    }
    if(c == '\'')
    {
      if(!is_double_quotes)//si on etait dans le pas dans le double cote
      {
        is_quotes = !is_quotes;
        continue;
      }
    }
    if(c == ' ' && !(is_quotes || is_double_quotes))//si on est dans une simple quotes ou dans une double quote au moins
    {
      if(!currentString.empty()) //verifier que le caractère précedent n'etait pas un espace
      {
        args.push_back(currentString);
        currentString.clear();
      }
    }
    else
    {
      currentString += c;
    }
  }

  if(!currentString.empty())
    args.push_back(currentString);
  return args;
}

std::vector<std::string> getExecAndArgs(const std::string& cmd)
{
  std::vector<std::string> args;
  size_t pos, begin = 1;
  if(cmd[0] == '"')
    pos = cmd.find('"',begin);
  else if(cmd[0] == '\'')
    pos = cmd.find('\'',begin);
  args.push_back(cmd.substr(begin,pos-1)); //extrait la chaine en ignorant le " donc -1
  args.push_back(cmd.substr(pos + 2,cmd.size())); //extrait la suite en ignore le " et l'espace qui s'en suit. donc +2
  return args;
}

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

    if(input[0] == '"' || input[0] == '\'')
    {
      std::vector<std::string> exeAndArgs = getExecAndArgs(input);
      if (findCustomCmdWithNoPath(exeAndArgs[0]))
      {
          std::vector<char*> argv;
          for (auto& s : exeAndArgs) {
              argv.push_back(const_cast<char*>(s.c_str()));
          }

          argv.push_back(nullptr); // obligatoire

          pid_t pid = fork(); 
          if(pid == 0)
          {
            execvp(argv[0], argv.data());
            perror("execvp");
            exit(1);
          } else {
            waitpid(pid,nullptr,0);
          }
      }
      continue;
    }

    pos = input.find(' ',begin);
    words.push_back(input.substr(begin,pos - begin));
    words.push_back(input.substr(pos + 1, input.size() - begin)); //pos + 1 , ignore l'espace après la cmd
    
    if(!words.empty())
    {
      if(words[0] == "echo")
      {
        std::vector<std::string> echoMsgElements = getEchoElements(words[1]);
        for(std::string element : echoMsgElements)
        {
            std::cout << element << " ";
        }
        std::cout << std::endl;
      }
      else if(words[0] == "type")
      {
         if(isIntegreCmd(words[1]))
         {
            std::cout << words[1] << " is a shell builtin" << std::endl;
         }
         else
         {
            std::string pathDirWhereFoundCmd;
            bool foundCmd = findCustomCmd(words[1],pathDirWhereFoundCmd);
            if(foundCmd)
                std::cout << words[1] << " is "<< pathDirWhereFoundCmd<<"/"<<words[1]<< std::endl;
            else// si on a pas trouvé le fichier
               std::cout << words[1] << ": not found" << std::endl;
         }
      }
      else if(words[0] == "pwd")
      {
         char cwd[PATH_MAX];
         if(getcwd(cwd,sizeof(cwd)) != NULL)
         {
            std::cout << cwd << std::endl;
         }
      }
      else if(words[0] == "cd")
      {
        const char *pathToGo;
        if(words[1] == "~") //on retourne à a racine du projet
        {
           fs::path current_path = fs::current_path();
           fs::path rootPath = current_path.root_directory();//recuperer le path de la racine
           #if defined(_WIN32) || defined(_WIN64)
              pathToGo = getenv("USERPROFILE");
           #elif defined(__linux__) || defined(__APPLE__)
               pathToGo = getenv("HOME");
           #else 
              #error "Unknow platform"
           #endif
        }
        else
        {
          pathToGo = words[1].c_str();
        }
        if(chdir(pathToGo)) //si le chemin spécifier après recherche est invalide
        {
          std::cerr << "cd: "<<words[1]<<": No such file or directory" << std::endl;
        }
      }
      else
      {
        std::string pathDirWhereFoundCmd;
        if(findCustomCmd(words[0],pathDirWhereFoundCmd))
        {
          system(input.c_str());
        }
        else
           std::cout << input << ": command not found" << std::endl;
      }
    }
    else 
    {
        std::cout << input << ": command not found" << std::endl;
    }
  }
  return 0;
}
