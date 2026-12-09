int read_line(int client, char* out, char* buf, ssize_t *len){

    char *n1; // Pointer to the end of the first request line:
    n1 = memchr(buf,'\n',*len);

    // Not a full line
    if(n1 == NULL) return 0;


    *n1 = '\0';

    // printf("[sv] Got message, first line is: %s\n", buf);

    strcpy(out, buf);

    ssize_t used = (n1-buf)+1;

    memmove(buf, buf+used, *len-used);

    *len-=used;

    return 1;

    // printf("[sv] Remaining buffer: %.*s\n", (int)*len, buf);
}