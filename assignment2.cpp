 #include <iostream>
 #include <fstream>
 #include <string>
 
 class DNSManager {
 public:
     DNSManager() {}
     ~DNSManager() {}
 
     /**
      * Reads the DNS file and returns the IP address for the given domain.
      * Returns an empty string if the domain is not found or if the file cannot be opened.
      */
     std::string getIPFromDNS(const std::string &domain, const std::string &dnsFileName) {
         std::ifstream file(dnsFileName);
         if (!file) {
             std::cerr << "Error opening DNS file: " << dnsFileName << std::endl;
             return "";
         }
 
         std::string line;
         while (std::getline(file, line)) {
             // format: domain=ip
             std::size_t pos = line.find('=');
             if (pos != std::string::npos) {
                 std::string fileDomain = line.substr(0, pos);
                 std::string fileIP = line.substr(pos + 1);
                 if (fileDomain == domain) {
                    // Found the domain
                     return fileIP;  
                 }
             }
         }
         // Domain not found
         return "";  
     }
 
     /**
      * Updates the IP address in the DNS file for the given domain.
      * If the domain does not exist, this function will add a new entry.
      */
     bool updateIPInDNS(const std::string &domain, const std::string &newIP, const std::string &dnsFileName) {
         std::ifstream fileIn(dnsFileName);
         if (!fileIn) {
             std::cerr << "Error opening DNS file for reading: " << dnsFileName << std::endl;
             return false;
         }
 
         bool found = false;
         std::string content;
         std::string line;
 
         // Read the entire DNS file and update (or plan to add) the domain
         while (std::getline(fileIn, line)) {
             std::size_t pos = line.find('=');
             if (pos != std::string::npos) {
                 std::string fileDomain = line.substr(0, pos);
                 std::string fileIP = line.substr(pos + 1);
                 if (fileDomain == domain) {
                     // Update this domain's IP
                     fileIP = newIP;
                     found = true;
                 }
                 content += fileDomain + "=" + fileIP + "\n";
             } else {
                 // If line doesn't match "domain=ip" format, keep it as is
                 content += line + "\n";
             }
         }
         fileIn.close();
 
         // If domain was never found, append it
         if (!found) {
             content += domain + "=" + newIP + "\n";
         }
 
         // Rewrite the DNS file with updated content
         std::ofstream fileOut(dnsFileName, std::ios::trunc);
         if (!fileOut) {
             std::cerr << "Error opening DNS file for writing: " << dnsFileName << std::endl;
             return false;
         }
         fileOut << content;
         fileOut.close();
 
         return true;
     }
 
     /**
      * Prints the contents of the DNS file to standard output.
      */
     void printDNSFile(const std::string &dnsFileName) {
         std::ifstream file(dnsFileName);
         if (!file) {
             std::cerr << "Error opening DNS file: " << dnsFileName << std::endl;
             return;
         }
 
         std::cout << "DNS file contents (" << dnsFileName << "):" << std::endl;
         std::string line;
         while (std::getline(file, line)) {
             std::cout << line << std::endl;
         }
         file.close();
     }
 
     /**
      * Adds or updates the DNS file with the given domain and IP.
      */
     void addOrUpdateDNS(const std::string &domain, const std::string &ip, const std::string &dnsFileName) {
         updateIPInDNS(domain, ip, dnsFileName);
     }
 };
 
 class CacheManager {
 private:
     /**
      * A Node in the doubly linked list (LRU cache).
      */
     struct Node {
         std::string domain;
         std::string ip;
         Node *prev;
         Node *next;
         Node(const std::string &d, const std::string &i)
             : domain(d), ip(i), prev(nullptr), next(nullptr) {}
     };
 
     Node *head;        
     Node *tail;        
     int capacity;      
     int size;          
     DNSManager dnsManager;  
 

     void moveToFront(Node *node) {
         if (!node || node == head) return;
 
         // Detach node from current position
         if (node->prev) {
             node->prev->next = node->next;
         }
         if (node->next) {
             node->next->prev = node->prev;
         }
         if (node == tail) {
             tail = node->prev;
         }
 
         // Insert at head
         node->prev = nullptr;
         node->next = head;
         if (head) {
             head->prev = node;
         }
         head = node;
         if (!tail) {
             tail = node;
         }
     }
 
     void removeNode(Node *node) {
         if (!node) return;
 
         if (node->prev) {
             node->prev->next = node->next;
         } else {
             // node is head
             head = node->next;
         }
         if (node->next) {
             node->next->prev = node->prev;
         } else {
             // node is tail
             tail = node->prev;
         }
 
         delete node;
         size--;
     }
 
     void addToFront(const std::string &domain, const std::string &ip) {
         Node *newNode = new Node(domain, ip);
         newNode->next = head;
         if (head) {
             head->prev = newNode;
         }
         head = newNode;
         if (!tail) {
             // If the list was empty
             tail = newNode;
         }
         size++;
     }
 
     /**
      * Find a node by domain name in the linked list.
      * Returns the pointer to the node if found, or nullptr if not found.
      */
     Node *findNode(const std::string &domain) {
         Node *current = head;
         while (current) {
             if (current->domain == domain) {
                 return current;
             }
             current = current->next;
         }
         return nullptr;
     }
 
 public:
     CacheManager(int cap) : head(nullptr), tail(nullptr), capacity(cap), size(0) {}

     ~CacheManager() {
         Node *current = head;
         while (current) {
             Node *temp = current;
             current = current->next;
             delete temp;
         }
     }
 
     std::string getIPAddress(const std::string &domain) {
         // Check if the domain is already in the cache
         Node *node = findNode(domain);
         if (node) {
             // Move to front, return the cached IP
             moveToFront(node);
             return node->ip;
         } else {
             // look up from DNS
             // by test we assume we have a dns.txt file
             std::string ip = dnsManager.getIPFromDNS(domain, "dns.txt");
             if (ip.empty()) {
                 // Domain not found in DNS
                 return "Not found in DNS";
             }
 
             // Insert this new domain->ip mapping into the cache
             if (size == capacity) {
                 // Evict the least recently used
                 removeNode(tail);
             }
             addToFront(domain, ip);
             return ip;
         }
     }
 
     void printCache() {
         std::cout << "Cache contents (most recent first):" << std::endl;
         Node *current = head;
         while (current) {
             std::cout << "  " << current->domain << " -> " << current->ip << std::endl;
             current = current->next;
         }
     }
 
     /**
      * Cleans up the cache by comparing each entry against the DNS file:
      *   - If the domain no longer exists in DNS, remove it from the cache.
      *   - If the IP has changed in DNS, update the cache and move to front.
      */
     void cleanUpCache(const std::string &dnsFileName) {
         Node *current = head;
         while (current) {
             Node *nextNode = current->next; 
             std::string ip = dnsManager.getIPFromDNS(current->domain, dnsFileName);
 
             if (ip.empty()) {
                 // Domain not found in DNS -> remove from cache
                 removeNode(current);
             } else if (ip != current->ip) {
                 // IP has changed -> update and move to front
                 current->ip = ip;
                 moveToFront(current);
             }
             current = nextNode;
         }
     }

     void printDNSFile(const std::string &dnsFileName) {
         dnsManager.printDNSFile(dnsFileName);
     }
 
     /**
      *   Updating a domain in DNS 
      *   1) Prompts for domain & IP.
      *   2) Updates the DNS file.
      *   3) Updates the cache 
      */
     void addUpdate(const std::string &dnsFileName) {
         std::cout << "Enter domain to add/update: ";
         std::string domain;
         std::cin >> domain;
 
         std::cout << "Enter IP: ";
         std::string ip;
         std::cin >> ip;
 
         // 1. Update DNS
         dnsManager.addOrUpdateDNS(domain, ip, dnsFileName);
 
         // 2. Update or insert in cache
         Node *node = findNode(domain);
         if (node) {
             // Update IP and move to front
             node->ip = ip;
             moveToFront(node);
         } else {
             // Not in cache -> add
             if (size == capacity) {
                 // Evict LRU
                 removeNode(tail);
             }
             addToFront(domain, ip);
         }
     }
 };
 
 
 int main() {
     // Create a cache of capacity 5
     CacheManager cacheManager(5);
 
     // Fill the cache to its maximum capacity
     std::cout << "IP address for www.example.com: "
               << cacheManager.getIPAddress("www.example.com") << std::endl;
     std::cout << "IP address for www.google.com: "
               << cacheManager.getIPAddress("www.google.com") << std::endl;
     std::cout << "IP address for www.github.com: "
               << cacheManager.getIPAddress("www.github.com") << std::endl;
     std::cout << "IP address for www.stackoverflow.com: "
               << cacheManager.getIPAddress("www.stackoverflow.com") << std::endl;
     std::cout << "IP address for www.reddit.com: "
               << cacheManager.getIPAddress("www.reddit.com") << std::endl;
 
     // Print the cache contents
     cacheManager.printCache();
 
     // Access an existing entry to update its position in the LRU list
     std::cout << "IP address for www.google.com: "
               << cacheManager.getIPAddress("www.google.com") << std::endl;
 
     // Add a new entry, which should evict the least recently used entry
     std::cout << "IP address for www.twitter.com: "
               << cacheManager.getIPAddress("www.twitter.com") << std::endl;
 
     // Print the cache contents again to verify the eviction
     cacheManager.printCache();
 
     // Modify the DNS file to simulate changes
     std::ofstream dnsFile("dns.txt", std::ios::trunc);
     dnsFile << "www.example.com=192.168.1.101" << std::endl;
     dnsFile << "www.google.com=8.8.8.8" << std::endl;
     dnsFile << "www.github.com=192.30.255.113" << std::endl;
     dnsFile << "www.stackoverflow.com=151.101.1.69" << std::endl;
     dnsFile << "www.reddit.com=151.101.1.70" << std::endl;
     dnsFile.close();
 
     // Clean up the cache (remove stale entries, update changed IPs)
     cacheManager.cleanUpCache("dns.txt");
 
     // Print the cache contents again to verify the cleanup
     cacheManager.printCache();
 
     // Print the contents of the DNS file
     cacheManager.printDNSFile("dns.txt");
 
     // Test the add_update function (prompts user for domain/IP)
     cacheManager.addUpdate("dns.txt");
     
 
     // Print the cache and DNS file contents again to verify the changes
     cacheManager.printCache();
     cacheManager.printDNSFile("dns.txt");

     /*
    //added pause
    //since :The code itself is functioning as expected—it's just that when it finishes running, the program exits immediately. In many terminal environments (or when double-clicking an executable), the console window closes right after the program ends, so you don't get a chance to see the final output.
     std::cout << "Press Enter to exit...";
     std::cin.ignore(); // ignore any leftover newline
     std::cin.get();
    */
     return 0;
 }
 