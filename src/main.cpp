//By ATI Ferdinand 
// Email : atiferdinand31@gmail.com
#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <vector>
#include <dirent.h>
#include <cstdlib>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits>
#include <filesystem>
#include <algorithm>
#include <set>
#include <termios.h>

namespace fs = std::filesystem;

bool restartGetCmd = false;

const std::string integre_cmds[] = {
  "echo","exit","type","pwd","cd","history"
};

const char echapChar[] = {
  '"','\\'
};

int oldCmdStorePosition = 0;//on garde la dernière position de la commande stocké dans le fichier(ceci est utile pour history -a)

std::vector<std::string> oldCmds;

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

void removeDuplicates(std::vector<std::string> &vec) {
    // Utiliser un set pour filtrer les doublons
    std::set<std::string> uniqueElements(vec.begin(), vec.end());

    // Remplacer le contenu du vector par les éléments uniques
    vec.assign(uniqueElements.begin(), uniqueElements.end());
}

std::string cleanString(const std::string& s)
{
    std::string result;
    for (char c : s) {
        if (c >= 32 && c <= 126) // caractères imprimables ASCII
            result += c;
    }
    return result;
}


void print(const std::string& content)
{
  write(STDOUT_FILENO,content.c_str(),content.size());
}

void println(const std::string& content)
{
  write(STDOUT_FILENO,content.c_str(),content.size());
  write(STDOUT_FILENO,"\n",1);
}

void printError(const std::string& content)
{
  write(STDERR_FILENO,content.c_str(),content.size());
  write(STDERR_FILENO,"\n",1);
}

void printOnOneLine(const std::vector<std::string>& elements)
{
  write(STDOUT_FILENO,"\n",1);
  for(std::string element : elements)
  {
    write(STDOUT_FILENO,element.c_str(),element.size());
    write(STDOUT_FILENO,"  ",2);
  }
  write(STDOUT_FILENO,"\n",1);
}

void redirectOutputToFile(const std::string& file_name,int fd_Who_Redirect,bool append = false)
{
  int fd;
  if(append)
    fd = open(file_name.c_str(),O_CREAT|O_WRONLY|O_APPEND,0644);//descripteur de la sortie vers un fichier
  else
    fd = open(file_name.c_str(),O_CREAT|O_WRONLY|O_TRUNC,0644);//descripteur de la sortie vers un fichier
  dup2(fd,fd_Who_Redirect); //on traduit la sortie 1 , sortie standard, comme sortie vers le fichier, pas le terminal
  close(fd);
}

void runCmd(std::vector<std::string>& cmdAndArgs)
{
  std::vector<char*> argv;
  for (auto& s : cmdAndArgs) {
      argv.push_back(const_cast<char*>(s.c_str()));
  }

  argv.push_back(nullptr); // obligatoire

  pid_t pid = fork(); //on demarre un autre processus enfant
  if(pid == 0)
  {
    execvp(argv[0], argv.data()); //si on est dans l'enfant, on lance le processus dans ce dernier
    perror("execvp");//si execvp à echoué, cette ligne serait atteinte
    exit(1); //on quitte alors le processus enfant
  } else {
    waitpid(pid,nullptr,0); //si on est dans le parent , on attent que l'enfant termine sont processus
  }
}

std::vector<std::string> getStoreCmdToFile(const std::string& file_name)
{
  std::vector<std::string> oldCmds;
  std::ifstream file(file_name);
  if(!file)
    return oldCmds;
  std::string line;
  while (std::getline(file,line))
  {
    oldCmds.push_back(line);
  }
  file.close();
  return oldCmds;
}

void setStoreCmdToFile(const std::vector<std::string>& cmds,const std::string& file_name,bool append = false)
{
  std::ofstream out;
  if(append)
    out.open(file_name,std::ios::app);
  else
    out.open(file_name);
  if(!out)
    return;
  for(std::string cmd : cmds)
  {
    out << cmd << "\n";
  }
  out.close();
}

void runIntegreCmd(const std::vector<std::string>& Args)
{
  if(Args[0] == "echo")
  {
    if(Args.size() > 1){
      std::vector<std::string> echoMsgElements = getEchoElements(Args[1]);
      for(int i = 0; i < echoMsgElements.size() ; i++)
      {
        if(i == echoMsgElements.size() - 1)
          print(echoMsgElements[i]); //dernier element sans espace à la fin
        else
          print(echoMsgElements[i]+" ");
      }
      print("\n");
    }
  }
  else if(Args[0] == "type")
  {
      if(isIntegreCmd(Args[1]))
      {
        println(Args[1]+" is a shell builtin");
      }
      else
      {
        std::string pathDirWhereFoundCmd;
        bool foundCmd = findCustomCmd(Args[1],pathDirWhereFoundCmd);
        if(foundCmd)
            println(Args[1]+" is "+pathDirWhereFoundCmd+"/"+Args[1]);
        else// si on a pas trouvé le fichier
            printError (Args[1]+": not found");
      }
  }
  else if(Args[0] == "pwd")
  {
      char cwd[PATH_MAX];
      if(getcwd(cwd,sizeof(cwd)) != NULL)
      {
        println(cwd);
      }
  }
  else if(Args[0] == "cd")
  {
    const char *pathToGo;
    if(Args[1] == "~") //on retourne à a racine du projet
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
      pathToGo = Args[1].c_str();
    }
    if(chdir(pathToGo)) //si le chemin spécifier après recherche est invalide
    {
      printError("cd: "+Args[1]+": No such file or directory");
    }
  }
  else if(Args[0] == "history")
  {
    if(Args.size() == 1){
      for(int i = 0; i < oldCmds.size(); i++ )
      {
        std::string cmd = oldCmds[i];
        println(std::to_string(i)+" "+cmd);
      }
    }
    else if(Args[1] == "-r")
    {
      std::string file_name = Args[2];
      std::vector<std::string> storeCmds = getStoreCmdToFile(file_name);
      oldCmds.insert(oldCmds.end(),storeCmds.begin(),storeCmds.end()); //on ajoute à l'histo les commandes du store dans le fichier
    }
    else if(Args[1] == "-w")
    {
      std::string file_name = Args[2];
      setStoreCmdToFile(oldCmds,file_name);
    }
    else if(Args[1] == "-a")
    {
      /**
       * L'option -a ajoute à la fin du fichier les nouvelles commandes saisi 
       * après le précédent history -a , ceci afin d'éviter de dupliquer les 
       * même commande dans le fichier historique.
       */
      std::string file_name = Args[2];
      std::vector<std::string> cmdHistory;
      for(int i = oldCmdStorePosition; i < oldCmds.size(); i++)
      {
        cmdHistory.push_back(oldCmds[i]);
      }
      oldCmdStorePosition = oldCmds.size();
      setStoreCmdToFile(cmdHistory,file_name,true);
    }
    else
    {
      int number_of_old_cmds = std::stod(Args[1]);
      for(int i = oldCmds.size() - number_of_old_cmds; i < oldCmds.size(); i++)
      {

        std::string cmd = oldCmds[i];
        println(std::to_string(i)+" "+cmd);
      }
    }
  
  }
}

bool findRedirectOutput(std::string& cmd)
{
  bool findRedirect = false;
  bool findRedirectError = false;
  std::string file_name;
  std::string error_file_name;
  bool appendInFile = false;
  bool ignoreNextGuillement = false;//ce flag permet d'ignorer le second guillements en cas d'append, pour eviter les problèmes
  for(int i = 0; i < cmd.size() ; i++)
  {
    if(cmd[i] == '>')
    {
      if(ignoreNextGuillement)
         continue;//on ignore le second guillements
      //on trouve 2 guillements >>
      if(cmd[i+1] == '>') {
        appendInFile = true;
        ignoreNextGuillement = true;
      }
      if(cmd[i-1] == '2')
      {
        findRedirectError = true; //la redirection d'erreur a été detecté 2>
        findRedirect = false;
        continue;
      }
      findRedirect = true; // si il n'y a pas de 2 , c'est qu'on ne redirige pas la sortie standard d'erreur
      continue;
    }
    if((findRedirect || findRedirectError) && cmd[i] != ' ')
    {
      file_name += cmd[i];
    }
  }
  if(!file_name.empty())
  {
    //on fonction de la sortie , on redirige vers le fd concerné
    if(findRedirect)
      redirectOutputToFile(file_name,STDOUT_FILENO,appendInFile); //si on trouve le nom du fichier on redirige la sortie vers ce fichier
    
    //si c'est une redirection d'erreur, on redirige même la sortie stdout vers le fichier d'erreur 
    if(findRedirectError)
    {
      redirectOutputToFile(file_name,STDERR_FILENO,appendInFile); //si on trouve le nom du fichier on redirige la sortie vers ce fichier
    }
  }
  /**
   * Si il y a une redirection on supprime la chaine qui concerne la redirection de la commande
   * afin de garder la commande propre. Ex:  echo bro > out.txt donne echo bro
   */
  if(findRedirect | findRedirectError)
  {
    int pos = cmd.find('>',0);
    cmd = cmd.substr(0,pos - 1);
  }
  return findRedirect | findRedirectError;
}

std::vector<std::string> getAllPathCmd()
{
  std::vector<std::string> allCmds;
  //tout les chemins dans le path
  const char* chemin = std::getenv("PATH");
  std::vector<std::string> pathDirs = getPathDirectories(chemin); //on recupère tout les chemins
  
  //pour chaque chemin
  for(std::string dir : pathDirs)
  {
      DIR *d;
      struct dirent *dirt;
      d = opendir(dir.c_str());
      if(d)
      {
        while ((dirt = readdir(d)) != NULL)
        {
            std::string fullPath =  dir+"/"+dirt->d_name;
            if(access(fullPath.c_str(),X_OK) == 0) //si c'est un executable
            {
              allCmds.push_back(dirt->d_name);
            }
        }
      }
      closedir(d);//fermer le dossier 
  }
  return allCmds;
}

std::string getLongCommonPrefix(const std::vector<std::string>& matchs)
{
  if(matchs.empty()) return "";
  const std::string& first = matchs[0];
  size_t lcpLength = first.size();
  for (size_t i = 1; i < matchs.size(); ++i) {
      const std::string& word = matchs[i];
      lcpLength = std::min(lcpLength, word.size());
      for (size_t j = 0; j < lcpLength; ++j) {
          if (first[j] != word[j]) {
              lcpLength = j;
              break;
          }
      }
  }
  std::string lcp = first.substr(0, lcpLength);

  // Vérifier si le LCP est exactement présent dans la liste des matchs
  if(std::find(matchs.begin(), matchs.end(), lcp) != matchs.end()) {
      return lcp; // LCP existe dans la liste
  }

  return "";
}

std::vector<std::string> findautoCompleteCmd(const std::string& InputCmd)
{
  std::vector<std::string> autoCpltContent;
  bool findNext = false;
  std::vector<std::string> customCmdAll = getAllPathCmd();
  for(std::string cmd : integre_cmds) //on parcours toutes les commande builttin et on les ajoutes au commande
  {
    customCmdAll.insert(customCmdAll.begin(),cmd); //on ajoute les builltins au début
  }

  for(std::string cmd : customCmdAll)
  {
    findNext = false;
     /**
      * On coupe la commande pour quelle soit à la même taille que l'entrée .
      * ex : clear et input = clea donc on a : truncCmd = clear
      * ex: lsof et input = exi donc on obtient : truncCmd = lso, et on fait la comparaison direct
      */
     std::string truncCmd = cmd.substr(0,InputCmd.size());
     if(truncCmd == InputCmd)
     {
      findNext = true;
     }     
     if(findNext && (cmd.size() > InputCmd.size()))
     {
      //std::string content = cmd.substr(InputCmd.size(),cmd.size() - truncCmd.size()); //on retourne le reste de la chaine de la commande reel
      //content += ' ';
      autoCpltContent.push_back(cmd);
     }
  }
  if(!autoCpltContent.empty())
    std::sort(autoCpltContent.begin(),autoCpltContent.end()); //ordonner les éléments de A-Z
  else
    write(STDOUT_FILENO,"\a",1); //sonner , aucun complétion trouvé
  return autoCpltContent;
}

std::vector<std::string> getCmdArgs(const std::string & input)
{
  std::vector<std::string> Args;
  std::string word;
  bool inSimplesQuotes = false;
  bool inDoublesQuotes = false;
  bool isEcho = false; //Les arguments avec la commande echo se traite différements
  for(int i = 0; i< input.size(); i++)
  {
    char c = input[i];
    switch (c)
    {
      case '\\': //le antislash ajoute le caratère après lui peut importe ce caratère
        word += input[i+1];
        i++; //on augmente i pour ignorer le caratère après le antishlash
        break;
      case '"':
        inDoublesQuotes = !inDoublesQuotes;
        break;
      case '\'':
        inSimplesQuotes = !inSimplesQuotes;
        break;
      case ' ':
        if(!inDoublesQuotes && !inSimplesQuotes && !word.empty())
        {
          if(word == "echo")
          {
            isEcho = true;
            break;
          }
          Args.push_back(word);
          word.clear();
          break;
        }
      default:
        word += c;
        break;
    }
    if(isEcho)
      break;
  }

  if(isEcho)
  {
    size_t pos,begin = 0;
    pos = input.find(' ',begin);
    if(pos != std::string::npos){
      Args.push_back(input.substr(begin,pos - begin));
      while (input[pos + 1] == ' ') pos++;
      Args.push_back(input.substr(pos + 1, input.size() - begin)); //pos + 1 , ignore l'espace après la cmd
    }
    else
    {
      Args.push_back(input);
    }
    return Args;
  }
  Args.push_back(word);
  return Args;
}

//effacer le terminal d'un certains caratères
void clearTermi(const size_t size)
{
  if(!size) return;
  for(size_t i = 0; i < size; i++)
  {
    write(STDOUT_FILENO,"\b \b",3); 
  }
}

std::string readCmd(std::string optionalInitBuf = "")
{
  /**
   * Désactivation du mode canonique du terminal afin de detecter les caractères spéciaux
   * ex :  tab , espace, ech ,...etc
  */
  termios old,newt;
  tcgetattr(STDIN_FILENO,&old);
  newt = old;
  newt.c_lflag &= ~(ICANON | ECHO); //Pas canonique , pas echo
  tcsetattr(STDIN_FILENO,TCSANOW,&newt);

  //Lecture des caractères
  restartGetCmd = false;//toujours l'init à false
  std::string buffer;
  buffer += optionalInitBuf;
  char c ;
  int pos = 0;
  int remoteHistoryPos = 0;
  int numbrOfClic = 0;
  bool oneAddBuf = false;
  while(1)
  {
    read(STDIN_FILENO,&c,1);
    if(c == '\n')
    {
      tcsetattr(STDIN_FILENO,TCSANOW,&old);//on quitte le mode canonique
      write(STDOUT_FILENO,"\n",1); //affiche le retour à la ligne
      return buffer;
    }
    else if(c == '\t') //touch tab
    {
      numbrOfClic++; 
      std::vector<std::string> autoCompleteContents = findautoCompleteCmd(buffer);
      removeDuplicates(autoCompleteContents); //supprimer toutes les commandes qui se sont dupliqué
      if(numbrOfClic == 1)
      {
        if(autoCompleteContents.empty())
        {
          numbrOfClic = 0;
        }
        if((autoCompleteContents.size() == 1)) //si c'est juste une seule commande on a trouvé on fait l'autocomplétion
        {
          std::string truncCmd = autoCompleteContents[0].substr(0,buffer.size()); //on extrait la partie que le user a déjà saisi
          std::string restOfCmd = autoCompleteContents[0].substr(buffer.size(),autoCompleteContents[0].size() - truncCmd.size()); //on retourne le reste de la commande reel
          restOfCmd += ' '; //ajout un espace devant l'autocomplétion
          buffer += restOfCmd;
          write(STDOUT_FILENO,restOfCmd.c_str(),restOfCmd.size());
          numbrOfClic = 0;
        } 
        else  //si on a plus qu'une commande trouvé
        {
          if(!autoCompleteContents.empty())
          {
            std::string lcp = getLongCommonPrefix(autoCompleteContents); 
            if(!lcp.empty()) //si il y a un lcp (long commun préfix)
            {
              write(STDOUT_FILENO,"\a",1);
              std::string truncCmd = lcp.substr(0,buffer.size()); //on extrait la partie que le user a déjà saisi
              std::string restOfCmd = lcp.substr(buffer.size(),autoCompleteContents[0].size() - truncCmd.size()); //on retourne le reste de la commande reel
              buffer += restOfCmd;
              write(STDOUT_FILENO,restOfCmd.c_str(),restOfCmd.size());
              numbrOfClic = 0;
            }
            else
            {
              write(STDOUT_FILENO,"\a",1); //premier bip avant de passer à l'affichage des commande disponible
            }
          } 
        } 
      }
      else if(numbrOfClic == 2)
      {
        printOnOneLine(autoCompleteContents);
        numbrOfClic = 0;
        restartGetCmd = true;
        break;
      }
    }
    else if(c == 127) //backspace
    {
      if(!buffer.empty())
      {
        buffer.pop_back();//on supprime le dernier caractère
        /**
         * efface le caratère dans le terminal . Le \\b recule le curseur d'un caractère 
         * ' ' , ajoute un espace , et le dernier \\b recule encore le curseur d'un caratère
         */
        write(STDOUT_FILENO,"\b \b",3); 
      }
    }
    else if(c == '\x1b')//caractère d'échappement
    {
      //'\x1b' '[' 'A' (la reception successif de ses trois caratères signifie flèche de haut le char[3] 'A' haut et 'B' bas)
      if(!oneAddBuf){
        if(!buffer.empty()) {
          oldCmds.push_back(buffer);// on mémorise le buffer actuel pour pouvoir le restaurer si demandé 
          remoteHistoryPos = oldCmds.size() - 1;
        }
        else
        {
          remoteHistoryPos = oldCmds.size();
        }
        oneAddBuf = true;
      }
      char seq[2];
      read(STDIN_FILENO,&seq[0],1); //on lit le caratère suivant
      read(STDIN_FILENO,&seq[1],1);
      if(seq[0] == '[')
      {
        if(seq[1] == 'A') //flèche haut
        {
          if(remoteHistoryPos > 0) {
            remoteHistoryPos--;
          }
        } else if(seq[1] == 'B')
        {
          if(remoteHistoryPos < oldCmds.size() - 1){
              remoteHistoryPos++;
          }
        }
        clearTermi(buffer.size());
        buffer = oldCmds[remoteHistoryPos];
        print(buffer);
      }
    }
    else 
    {
      buffer += c;
      write(STDOUT_FILENO,&c,1);
    }
  }
  tcsetattr(STDIN_FILENO,TCSANOW,&old);
  return buffer;
}
/**
 * Suppression des espaces de début et de fin
 */
void trim(std::string& s)
{
    const std::string whitespace = " \t\n\r\f\v";

    // Supprimer les espaces au début
    size_t start = s.find_first_not_of(whitespace);
    if (start == std::string::npos) {
        s.clear(); // chaîne composée uniquement d'espaces
        return;
    }
    s.erase(0, start);

    // Supprimer les espaces à la fin
    size_t end = s.find_last_not_of(whitespace);
    s.erase(end + 1);
}

bool isPipeLineCmd(const std::string& cmd)
{
  bool isPipeCmd = false;
  bool isInQuotes = false;//detecter des chaines pour ne pas considérer le char | à l'interieur
  bool isInDoublesQuotes = false;
  for(char c : cmd)
  {
    if(c == '\'')
      isInQuotes = !isInQuotes;
    if(c == '"')
      isInDoublesQuotes = !isInDoublesQuotes;
    if(c == '|' && !(isInQuotes | isInDoublesQuotes))
    {
      isPipeCmd = true;
      break;
    }  
  }
  return isPipeCmd;
}

std::vector<std::string> getPipeLineCmdParts(const std::string& input)
{
  std::vector<std::string> parts;
  std::stringstream ss(input);
  std::string item;
  while (std::getline(ss,item,'|')) {
    parts.push_back(item);
  }
  return parts;
}

int main(int argc, char *argv[]) {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  /**
   * On récupère le nom du fichier historique depuis une variable 
   * environnement nommmé HISTFILE pour lire les commandes passées
   */
  const char * history_fileName = std::getenv("HISTFILE");
  if(history_fileName) //si cette variable environnement existe
  {
    oldCmds = getStoreCmdToFile(history_fileName);
  }

  while (true)
  {
    // Uncomment this block to pass the first stage
    print("$ ");
    std::string input;
    input = readCmd();
    if(!input.empty()) oldCmds.push_back(input);

    /**
     * si une demande de resaisit a été émis , lors de la recup des cmd (flag restartGetCmd actif ) 
     * alors on reaffiche le curseur et l'ancienne saisi , puis on fournit l'ancienne saisi 
     * au lecteur de commande afin de se baser sur ça pour allow au user de terminer sa commande,
     * après qu'il est vu les possibilitées.
     */
    while (restartGetCmd) 
    {
      print("$ ");
      print(input);
      input = readCmd(input);
    } 
    if(input.empty()) continue;//si commande vide

    /**
     * Si c'est une commande pipeline
     */
    if(isPipeLineCmd(input))
    {
      std::vector<std::string> cmds = getPipeLineCmdParts(input);//on récupère toutes les commandes inscrites dans l'entrée
      int currentPipe_fd[2]; //les 2 descripteur de fichier du tunnel pipe courant(Write & Read)
      int oldPipe_read_fd = -1;
      std::vector<pid_t> pids ; 
      for(int i = 0; i < cmds.size() ; i++)
      {
        if(cmds.size() == 1) {perror("Not pipe Cmd"); break;} //commande unique
        if((i < cmds.size() - 1))//si on est pas à la commande de fin on peut créer un tunel
          pipe(currentPipe_fd);

        pid_t pid = fork();
        if(pid < 0) { perror("fork"); exit(1);}
        pids.push_back(pid);
        if(pid == 0) {
          if(i == 0) //on ne transmet pas l'entrée stdint de la première commande au pipe(tunnel)
          {
            close(currentPipe_fd[0]); //on ferme le bout de lecture du pipe
            dup2(currentPipe_fd[1],STDOUT_FILENO); //stout vers le bout d'ecriture du pipe
            close(currentPipe_fd[1]); //fermer car inutile après le dup2
          }
          if(i != 0 && (i < cmds.size() - 1)) {
            close(currentPipe_fd[0]);
            dup2(oldPipe_read_fd,STDIN_FILENO);//On transmet son entrée de lecture au bout de lecture du précédent pipe
            dup2(currentPipe_fd[1],STDOUT_FILENO);  //on envoie le stdout actuel vers le bout d'ecriture du pipe
            close(currentPipe_fd[1]);// plus besoin parceque le stdout est placé à son endroit
            close(oldPipe_read_fd);
          }
          if(i == cmds.size() - 1) //autre traitement pour les commandes de fin
          {
            dup2(oldPipe_read_fd,STDIN_FILENO);
            close(oldPipe_read_fd);
            close(currentPipe_fd[0]);
            close(currentPipe_fd[1]);
          }

          trim(cmds[i]); //suppresion des espaces blancs dans la commande actuel
          /**
           * Exécution de la commande
           */
          std::vector<std::string> CmdArgs =  getCmdArgs(cmds[i]);
          if(isIntegreCmd(CmdArgs[0]))
          {
            runIntegreCmd(CmdArgs);
            _exit(0); //quitter l'enfant
          } else {
            std::vector<char*> argv;
            for (auto& s : CmdArgs) {
                argv.push_back(const_cast<char*>(s.c_str()));
            }
            argv.push_back(nullptr); // obligatoire
            execvp(argv[0],argv.data());
            perror("execvp failed");
            _exit(1); //en cas d'echec on quitte l'enfant
          }
        }
        if(pid > 0) //Dans le parent
        {
          if(oldPipe_read_fd != -1) //si bout de lecture precedent etait ouvert on le ferme d'abord
            close(oldPipe_read_fd); 
          //on mémorise le bout de lecture précédent
          if(i < cmds.size() - 1) // on est pas à la dernière commande
          {
            oldPipe_read_fd = currentPipe_fd[0];
            close(currentPipe_fd[1]);
          }
        }
      }
      close(oldPipe_read_fd);//on ferme le fd pour la dernière cmd
      for(pid_t p : pids)
      {
        waitpid(p,nullptr,0);
      }
      continue;
    }

    trim(input);//suppression des espaces blanc

    //implémenter la suppression d'espace en fin de commande
    if(input == "exit")
      break;

    /**
     * on creé un autre descipteur pour le terminal afin de pouvoir le restaurer vers le terminal après
     */
    int saved_terminal_error_fd = dup(STDERR_FILENO);
    int saved_terminal_fd = dup(STDOUT_FILENO);  
    /**
     * Ceci gère le : > out.txt 
     * on cherche si il y a une redirection de sortie 
     * puis on enlève la chaine concernant la redirection pour garder la commande seul
     */
    findRedirectOutput(input); 
    trim(input); //ressuprimer des espaces blancs s'il y en a

    std::vector<std::string> words;

    if(input[0] == '"' || input[0] == '\'')
    {
      std::vector<std::string> exeAndArgs = getExecAndArgs(input);
      if (findCustomCmdWithNoPath(exeAndArgs[0]))
      {
        runCmd(exeAndArgs);
      }
      continue;
    }
     
    words =  getCmdArgs(input);//on recupère la commande et ses arguments

    if(!words.empty())
    {
      if(isIntegreCmd(words[0]))
      {
        runIntegreCmd(words);
      }
      else
      {
        std::string pathDirWhereFoundCmd;
        if(findCustomCmd(words[0],pathDirWhereFoundCmd))
        {
          //runCmd(words);
          system(input.c_str()); //à changer
        }
        else
           printError(input+": command not found");
      }
    }
    else 
    {
        printError(input+": command not found");
    }

    /**
     * On restaure le descripteur vers la sortie du terminal pour la seconde commande
     */
    dup2(saved_terminal_error_fd,STDERR_FILENO);
    dup2(saved_terminal_fd,STDOUT_FILENO);
    close(saved_terminal_fd);
    close(saved_terminal_error_fd);
  }
  /**
   * On enregistre toutes les commandes dans le fichier historique (si il existe 
   * une variable env HISTFILE) à la fin du programme du shell
   */
  if(history_fileName)
    setStoreCmdToFile(oldCmds,history_fileName); 
  return 0;
}
