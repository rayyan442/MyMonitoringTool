## myMonitoringTool

	* Author: Rayyan Naseer
	* Date: 05/04/2026
	* Version: 2
## This project allows the user to display System stats in real time, in graphical form. With the real time display depending on inputted values of samples(system metrics taken at one point) and frequency(time between each sample taken). The user can also choose to not display certain system metrics. 

## Changes from version 2 implement concurrency and bug-fixes

## I solved this problem by first writing a basic sufficient parsing algorithm. I was able to logically write something that seemed sufficient. I would check the first two strings in the CLA to determine if they are positional arguments and then examining every string in the CLA. later after testing I realized it was prone to many errors including accepting invalid inputs, I looked up some ways to handle errors and modified the algorithm. After this was reading memory, using links provided as well as research of my own it wasn't difficult to understand how to obtain memory usage, and total memory as there were already well documented methods. Simply instantiate an object of type sysinfo, and return two of its fields. Next came CPU usage, once again using the provided documentation and well documented methods I realized I had to take two cpu readings and obtain the difference to get the usage, one problem was which readings to take, which cpu reading is considered idle and which is considered non idle, I made the assumption that everything except idle, is non idle. Also I used a structure to store the readings and I used two separate functions one to read and one to obtain the usage using two readings. Next was users, I simply had to instantiate a utmp object, fill it with a data before traversing and outputting its fields. After this I needed to set up graphs, I was unable to find many tips on this task. So instead using the readings I got and my knowledge of printf and ASCII I slowly and messily tried my best to replicate the format used in the assignment video I started with the cpu usage graph and that made the memory graphs logic exponentially easier. I also made it so that main calls the parsing function and then prints graphs or users or both based on the CLA. I added a helper function to reset screen each loop. Throughout all this I tried to maintain modularity to my best ability.

## Version 2 changes: Modularity improved by separating modules into different headers and C files. Separated printing users into collecting users and printing collected users in main. After that I created signal handlers by following the methods shown in the course notes as well as countless examples online. A read function to read from the pipe and dynamically allocate space to store that info. Now I had to focus on the concurrency aspect. I set error checks for each function call that could fail and separated the data collecting process into 3 child processes. Data is sent to parent through pipes and parent prints the output, this occurs during one iteration. The given/default delay occurs once between loops/samples, to ensure that I added certain checks in the middle and at the end of each loop. 

## Implementation:
The program reads system information from /proc to display memory usage, CPU load, and currently connected users. It accepts command-line arguments to select which metrics to show, the number of samples to collect, and the delay between samples. The program first parses the arguments, then collects data by forking child processes: one reads memory statistics, another reads CPU statistics, and a third gathers user information. Each child writes its results through a pipe, which the parent reads and parses. The collected data is stored in arrays for memory and CPU, which are used to generate simple graphs over time. Finally, the program prints the statistics and graphs according to the requested flags, updating the screen at each sampling interval, and handles Ctrl-C to allow the user to quit.

ii. Parse.h/parse.c – contains parse() which processes command-line arguments, sets flag variables, and performs error checking.

stats.h / stats.c – provides functions to gather system statistics:

	get_memory_usage() calculates the currently used memory by reading system information via sysinfo() and subtracting free memory from total memory.
	
	get_memory_total() returns the total system memory using sysinfo()
	
	read_cpu_stats() reads /proc/stat to obtain CPU time statistics, storing the idle and total times in a cpu_use structure.
	
	get_cpu_usage() calculates CPU usage as a percentage by comparing two cpu_use snapshots taken at different times
	
	collect_users() iterates through the user accounting database via utmp.h, writing information about currently logged-in users and their terminals to a pipe for the parent process to read.
	
display.h / display.c - implements most output functions:
	
	reset_screen() clears the terminal and moves the cursor to the top-left corner to prepare for a refreshed display.
	
	print_memory_graph() generates a simple text-based graph of memory usage over time. The graph is scaled to the total memory and includes row labels for clarity.

	print_cpu_graph() generates a similar text-based graph for CPU usage. The graph is scaled to 0–100% and includes labels to indicate maximum usage.

main.c coordinates the monitoring tool: parses command-line arguments, sets up signal handlers, repeatedly collects memory, CPU, and user data via child processes. Results are read through pipes, and displayed. The screen refreshes with each sample, and Ctrl-C allows the user to quit if they make a yes/no choice after.
	
	read_all() – Reads from a file descriptor until EOF

iii. parse() – Scans argv for positional arguments and known options. It uses strtol() with overflow checking to ensure numeric values are valid and positive. Based on the parsed arguments, it sets integer flags to determine which metrics to display. If no display flags are given, it defaults to showing the composite output.

get_memory_usage() – Calls sysinfo() to retrieve system memory statistics. It calculates used memory by subtracting free memory from total memory and converts the result into gigabytes. If sysinfo() fails, it prints an error message and returns -1.0.

get_memory_total() – Calls sysinfo() to get the total memory of the system and converts it to gigabytes. On failure, it prints an error message and returns -1.0.

read_cpu_stats() – Opens /proc/stat and reads the first line containing CPU time counters: user, nice, system, idle, iowait, irq, softirq. Taking idle as idle time, it fills a cpu_use structure with idle and total CPU time. If opening or parsing /proc/stat fails, it prints an error message and sets idle and total to zero.

get_cpu_usage() – Takes two snapshots of CPU statistics (previous and current) and computes the CPU usage percentage over the interval. It subtracts previous totals from current totals, calculates the idle difference, and returns (total - idle) / total * 100. If the total difference is zero, it returns 0.0 to avoid division by zero.

collect_users() – Uses setutent() to iterate through the user accounting database via getutent(). For each entry of type USER_PROCESS, it formats the username and terminal into a string and writes it to the provided file descriptor. After all entries are processed, it calls endutent() and closes the file descriptor.

read_all() takes a file descriptor (fd) and a pointer to a length variable (out_len). It allocates a dynamic buffer and reads chunks from the file descriptor in a loop until there’s no more data. If the buffer fills up, it doubles its capacity with realloc(). On any error, it prints an error and returns NULL

Print functions  – iterate over samples, compute row positions, and print the graphs

Main - For each sample, the program checks for Ctrl-C, then creates pipes and forks children for memory, CPU, and user data. Each child collects its metric, writes it to the pipe, and exits. The parent closes the write end, waits for the child, reads the data with read_all(), and stores it. After all children finish, the screen is reset, graphs are updated, and user info is printed. Delays are handled via tdelay or within the CPU child for accurate usage calculation.

## How to run: Program is written in C and using standard libraries on Linux, to compile simply use
make      (compiles)
make help (outputs a help message)
make clean(removes compiled files)

To run
./myMonitoringTool
## Functionalities and expected results:
It can display CPU usage graph, Memory usage graph, Logged-in users and any combination of the three by adding --memory, --cpu, --users, as a CLA. you can also control the number of samples used to display these graphs and time between samples
CLA: ./myMonitoringTool  [samples [tdelay]] [--memory] [--cpu] [--users] [--samples=N] [--tdelay=T] 
where the first two are positional arguments and must be at the start, eg:
./myMonitoringTool 10 2
./myMonitoringTool --cpu --samples=15
also non-positional arguments override positional ones if both are provided.
## Test cases: Has been tested for gibberish arguments, and values <=0 and does process the error in those cases. Tested to show time taken for execution is less than 1.01*samples*tdelay for reasonably large delays. Tested with individual and combined CLA's, works as intended.

## Disclaimers: When cpu usage is 0, it is covered by the x axis of the cpu usage graph.Also when samples*tedelay is small enough time will exceed this threshold. Specifically the worst at this is --cpu commands









# References:   GeeksforGeeks (2025) Error handling in C, GeeksforGeeks. Available at: https://www.geeksforgeeks.org/c/error-handling-in-c/ (Accessed: 10 February 2026)
		stackoverflow (2023) https://stackoverflow.com/questions/12102332/when-should-i-use-perror-and-fprintfstderr (Accessed: 10 February 2026)
		GeeksforGeeks (2025) String to int in C, https://www.geeksforgeeks.org/c/convert-string-to-int-in-c/ (Accessed: 10 February 2026)
		stackoverflow (2011) https://stackoverflow.com/questions/4229415/c-sysinfo-returning-bad-values-i686 (Accessed: 10 February 2026)
		stackoverflow (2016) https://stackoverflow.com/questions/34575285/read-proc-stat-information (Accessed: 10 February 2026)
		linuxvox      (2025) Sysinfo in Linux, https://linuxvox.com/blog/sysinfo-in-linux/#usage-methods (Accessed: 10 February 2026)
		technonthenet        C Language: fscanf function, https://www.techonthenet.com/c_language/standard_library_functions/stdio_h/fscanf.php (Accessed: 10 February 2026)
		stackoverflow (2022) https://stackoverflow.com/questions/23367857/accurate-calculation-of-cpu-usage-given-in-percentage-in-linux (Accessed: 10 February 2026)
		IDNT          (2019) Gathering CPU Utilization from /proc/stat, https://www.idnt.net/en-GB/kb/941772 (Accessed: 10 February 2026)
		stackoverflow (2021) https://stackoverflow.com/questions/26333279/reading-the-linux-utmp-file-without-using-fopen-and-fread (Accessed: 10 February 2026)
		man7 	      (2025) proc_cpuinfo(5) — Linux manual page, https://man7.org/linux/man-pages/man5/proc_cpuinfo.5.html (Accessed: 10 February 2026)
		man7 	      (2025) getutent(3) — Linux manual page, https://man7.org/linux/man-pages/man3/getutent.3.html (Accessed: 10 February 2026)
		man7 	      (2025) utmp(5) — Linux manual page, https://man7.org/linux/man-pages/man5/utmp.5.html (Accessed: 10 February 2026)
		stackoverflow (2025) https://stackoverflow.com/questions/1157209/is-there-an-alternative-sleep-function-in-c-to-milliseconds (Accessed: 10 February 2026)
		stackoverflow (2014) https://stackoverflow.com/questions/26528212/using-fscanf-to-skip-a-string (Accessed: 10 February 2026)
		version 2 citations:
		GeeksforGeeks (2025) SNPRINTF() in C, GeeksforGeeks. Available at: https://www.geeksforgeeks.org/c/snprintf-c-library/ (Accessed: 07 April 2026). 
		Pipe(2) - linux manual page. Available at: https://man7.org/linux/man-pages/man2/pipe.2.html (Accessed: 07 April 2026). 
		SIGACTION(2) - linux manual page. Available at: https://man7.org/linux/man-pages/man2/sigaction.2.html (Accessed: 07 April 2026).
		Read(2) - linux manual page. Available at: https://man7.org/linux/man-pages/man2/read.2.html (Accessed: 07 April 2026).  
		M. Chakhtoura                      7511 silver badge99 bronze badges et al. (2018) SIGACTION handler in C, Stack Overflow. Available at: https://stackoverflow.com/questions/53196981/sigaction-handler-in-c (Accessed: 07 April 2026). 
		PnP                      3 et al. (2011) Using realloc in C, Stack Overflow. Available at: https://stackoverflow.com/questions/8319216/using-realloc-in-c (Accessed: 07 April 2026). 
		Feldor                      2 et al. (2010) Catch ctrl-C in C, Stack Overflow. Available at: https://stackoverflow.com/questions/4217037/catch-ctrl-c-in-c (Accessed: 07 April 2026). 
		Koala                      4744 bronze badges et al. (2020) How do I grow a dynamic buffer with read()?, Stack Overflow. Available at: https://stackoverflow.com/questions/60357516/how-do-i-grow-a-dynamic-buffer-with-read (Accessed: 07 April 2026). 
		ztarky                      5311 silver badge66 bronze badges et al. (2018) Read an entire pipe - C, Stack Overflow. Available at: https://stackoverflow.com/questions/50004132/read-an-entire-pipe-c (Accessed: 07 April 2026). 
		nurgasemetey                      76833 gold badges1616 silver badges4040 bronze badges et al. (2014) Reading fully from file descriptor of unknown size, Stack Overflow. Available at: https://stackoverflow.com/questions/23034872/reading-fully-from-file-descriptor-of-unknown-size?utm_source=chatgpt.com (Accessed: 07 April 2026). 
		moped                      6599 bronze badges et al. (2016) Why does initializing a SIGINT variable with memset() help prevent SEG faults?, Stack Overflow. Available at: https://stackoverflow.com/questions/39502036/why-does-initializing-a-sigint-variable-with-memset-help-prevent-seg-faults (Accessed: 07 April 2026). 
		
		
		





		
		
		
		
		
		

