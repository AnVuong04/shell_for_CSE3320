#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>

#define WHITESPACE " \t\n"      // We want to split our command line up into tokens
                                // so we need to define what delimits our tokens.
                                // In this case  white space
                                // will separate the tokens on our command line

#define MAX_COMMAND_SIZE 255    // The maximum command-line size

#define MAX_NUM_ARGUMENTS 32 

void batch(const char *file_name);
void command(char *command_string);

int main( int argc, char * argv[] )
{

  // Checks for argc and does batch file, ASSUMING it works, otherwises prints error and exit(1)
  if(argc == 2)
  {
    batch(argv[1]);
    exit(0);
  } else if (argc > 2) // invalid number of arguments
  { 
    char error_message[30] = "An error has occurred\n";
    write(STDERR_FILENO, error_message, strlen(error_message));  
    exit(1);
  }

  char * command_string = (char*) malloc( MAX_COMMAND_SIZE );
  



  while( 1 )
  {
    // Print out the msh prompt
    printf ("msh> ");

    // Read the command from the commandi line.  The
    // maximum command that will be read is MAX_COMMAND_SIZE
    // This while command will wait here until the user
    // inputs something.
    while( !fgets (command_string, MAX_COMMAND_SIZE, stdin) );

    if(fgets(command_string, MAX_COMMAND_SIZE, stdin) == NULL)
    {
      exit(0);
    } else if (strcmp(command_string, "\n") == 0)
    {
      continue;
    }

    command(command_string);
    
  }

  return 0;
  // e2520ca2-76f3-90d6-0242ac1210022
}

void batch(const char *file_name)
{
  FILE *file = fopen(file_name, "r");

  if (file == NULL){ //checks for errors such as if file doesnt exist
    char error_message[30] = "An error has occurred\n";
    write(STDERR_FILENO, error_message, strlen(error_message));
    exit(1);
  }

  char command_string[MAX_COMMAND_SIZE];

  while (fgets(command_string, sizeof(command_string), file) != NULL) 
  {
    command(command_string);
  }
  fclose(file);

  exit(0);
}

void command(char *command_string)
{

  // whitespace check
  if (strlen(command_string) == 0 || command_string == NULL || strcmp(command_string, "\n") == 0)
  {
    return;
  }

  /* Parse input */
    char *token[MAX_NUM_ARGUMENTS];


    int token_count = 0;    

    char *output = NULL;
    int redirect_num = 0;
    int redirect_index = -1;                        
                                                           
    // Pointer to point to the token
    // parsed by strsep
    char *argument_pointer;                                         
                                                           
    char *working_string  = strdup( command_string );         

    if(working_string == NULL){
      char error_message[30] = "An error has occurred\n";
      write(STDERR_FILENO, error_message, strlen(error_message));
      exit(1);
    }         

    // we are going to move the working_string pointer so
    // keep track of its original value so we can deallocate
    // the correct amount at the end
    
    char *head_ptr = working_string;
    
    // Tokenize the input with whitespace used as the delimiter
    while ( ( (argument_pointer = strsep(&working_string, WHITESPACE ) ) != NULL) && (token_count < MAX_NUM_ARGUMENTS))
    {
      token[token_count] = strndup( argument_pointer, MAX_COMMAND_SIZE );
      if( strlen( token[token_count] ) == 0 )
      {
        token[token_count] = NULL;
      }
      if (strlen(argument_pointer) == 0)
      {
        continue;
      }
      if (strcmp(argument_pointer, ">") == 0) //detects redirection to get output
      {
        redirect_num++;
        if (token_count == 0) //redirect without prior command returns err
        {
          char error_message[30] = "An error has occurred\n";
          write(STDERR_FILENO, error_message, strlen(error_message));
          free(head_ptr);
          return;
        }
        redirect_index = token_count;
        continue;
      }

      if (redirect_index != -1 && output == NULL)
      {
        output = strndup(argument_pointer, MAX_COMMAND_SIZE);
        if (output == NULL)
        {
          char error_message[30] = "An error has occurred\n";
          write(STDERR_FILENO, error_message, strlen(error_message));
          free(head_ptr);
          return;
        }
        continue;
      }

      token[token_count] = strndup(argument_pointer, MAX_COMMAND_SIZE);
      if (token[token_count] == NULL)
      {
        char error_message[30] = "An error has occurred\n";
        write(STDERR_FILENO, error_message, strlen(error_message));
        free(head_ptr);
        return;
      }
        token_count++;
    }

    if (token_count == 0)
    {
      free(head_ptr); // constantly frees???
      return;
    }

    if (redirect_num > 1)
    {
      char error_message[30] = "An error has occurred\n";
      write(STDERR_FILENO, error_message, strlen(error_message));
      free(head_ptr);
      return;
    }


    // Now print the tokenized input as a debug check
    // \TODO Remove this code and replace with your shell functionality

    //int token_index  = 0;

    //if statements to strcmp tokens for commandline input
    //checks the first token parsed for the main command
    //following tokens will be in functionality of respective if statements
    if ((strcmp(token[0], "exit") == 0 || (strcmp(token[0], "quit") == 0)) && (token[0] != NULL)) // exit commands
    {
      if (token_count != 1)
      {
        char error_message[30] = "An error has occurred\n";
        write(STDERR_FILENO, error_message, strlen(error_message));
      } else
      {
        exit(0);
      }
    } else if (strcmp(token[0], "cd") == 0 && token[0] != NULL ) //cd command (must run with 1 arg)
    {
      if (token_count == 2)
      {
        if (chdir(token[1]) != 0)
        {
          char error_message[30] = "An error has occurred\n";
          write(STDERR_FILENO, error_message, strlen(error_message));
        }
      } else
      {
        char error_message[30] = "An error has occurred\n";
        write(STDERR_FILENO, error_message, strlen(error_message));
      }
      free(head_ptr);
      return;
    }

    if(redirect_index != -1 && output == NULL)
    {
      char error_message[30] = "An error has occurred\n";
      write(STDERR_FILENO, error_message, strlen(error_message));
      free(head_ptr);
      return;
    }

    if (redirect_index != -1 && output != NULL && token[redirect_index + 2] != NULL)
    {
      char error_message[30] = "An error has occurred\n";
      write(STDERR_FILENO, error_message, strlen(error_message));
      free(head_ptr);
      return;
    }

  // full path is used to search all available ones for valid matches before execv
  // int err is designed to make sure that the paths and if the cmds are even valid
    int err;
    char full_path[MAX_COMMAND_SIZE];
    char *path_list[] = {"/bin/", "/usr/bin/", "/usr/local/bin/", "./"};

    for (int j = 0; j < 4; j++)
    {

      memset(full_path, 0, sizeof(full_path));
      strcpy(full_path, path_list[j]);
      strcat(full_path, token[0]);

      if (access(full_path, X_OK) == 0)
      {
        execv(full_path, token);
        err = 0;
      } else{
        err = 1;
      }
    }

    if (err)
    {
      char error_message[30] = "An error has occurred\n";
      write(STDERR_FILENO, error_message, strlen(error_message));
      free(head_ptr);
      return;
    }

    // redirecting
    pid_t pid = fork();
    if (pid < 0) // error case for pid
    {
      char error_message[30] = "An error has occurred\n";
      write(STDERR_FILENO, error_message, strlen(error_message));
    } else if (pid == 0) // child case
    {
      if (redirect_num != -1 && output != NULL) // what they were originally set to
      {
        int fd = open(output, O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
        if (fd < 0)
        {
          char error_message[30] = "An error has occurred\n";
          write(STDERR_FILENO, error_message, strlen(error_message));
          exit(1);
        }

        dup2(fd, STDOUT_FILENO);
        close(fd);

        token[redirect_index] = NULL;
      }

      execvp(token[0], token);

      char error_message[30] = "An error has occurred\n";
      write(STDERR_FILENO, error_message, strlen(error_message));
      exit(1);
    } else{ // parent case
      int status;
      waitpid(pid, &status, 0);
    }

    //Cleaning memory allocated for tokens
    for (int k = 0; k < MAX_NUM_ARGUMENTS; k++)
    {
      if(token[k] != NULL)
      {
        free(token[k]);
      }
    }

  free( head_ptr );

  free(output);

  free(command_string);
}
