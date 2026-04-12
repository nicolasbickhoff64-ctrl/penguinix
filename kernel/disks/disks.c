// fat32_driver.c
#include <stdint.h>
#include <stddef.h>

// ----------------------------------------
// IDE/ATA Driver (simplificado, polling)
// ----------------------------------------
#define ATA_DATA       0x1F0
#define ATA_SECTOR_CNT 0x1F2
#define ATA_LBA_LO     0x1F3
#define ATA_LBA_MID    0x1F4
#define ATA_LBA_HI     0x1F5
#define ATA_CMD        0x1F7
#define ATA_STATUS     0x1F7
#define ATA_CTRL       0x3F6

#define MAX_TOKEN_LEN 256
#define MAX_LFN_ENTRIES 20

#define ATA_CMD_READ_SECTORS 0x20
#define ATA_SR_BSY 0x80
#define ATA_SR_DRQ 0x08

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static inline void insw(uint16_t port, void* buf, int count) {
    __asm__ volatile ("rep insw" : "+D"(buf), "+c"(count) : "d"(port) : "memory");
}

typedef struct {
    uint16_t name1[5];   // 5 primeiros chars
    uint16_t name2[6];   // próximos 6 chars
    uint16_t name3[2];   // últimos 2 chars
} lfn_name_part_t;


// Lê um setor LBA do disco master
void ide_read_sector(uint32_t lba, uint8_t* buf) {
    while (inb(ATA_STATUS) & ATA_SR_BSY); // espera disco livre
    outb(ATA_CTRL, 0);                  // selecionar canal master
    outb(ATA_SECTOR_CNT, 1);            // 1 setor
    outb(ATA_LBA_LO,  lba & 0xFF);
    outb(ATA_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_LBA_HI,  (lba >> 16) & 0xFF);
    outb(0x1F6, 0xE0 | ((lba >> 24) & 0x0F)); // LBA + master
    outb(ATA_CMD, ATA_CMD_READ_SECTORS);

    while (!(inb(ATA_STATUS) & ATA_SR_DRQ)); // espera DRQ
    insw(ATA_DATA, buf, 256);               // 256 words = 512 bytes
}

// ----------------------------------------
// FAT32 structures
// ----------------------------------------
typedef struct {
    uint8_t  jump[3];
    uint8_t  oem[8];
    uint16_t bytes_per_sector;
    uint8_t  sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t  num_fats;
    uint16_t root_entry_count;
    uint16_t total_sectors_16;
    uint8_t  media;
    uint16_t fat_size_16;
    uint16_t sectors_per_track;
    uint16_t num_heads;
    uint32_t hidden_sectors;
    uint32_t total_sectors_32;

    uint32_t fat_size_32;
    uint16_t ext_flags;
    uint16_t fs_version;
    uint32_t root_cluster;
    uint16_t fs_info;
    uint16_t backup_boot;
    uint8_t  reserved[12];
    uint8_t  drive_number;
    uint8_t  reserved1;
    uint8_t  boot_signature;
    uint32_t volume_id;
    uint8_t  volume_label[11];
    uint8_t  fs_type[8];
} __attribute__((packed)) fat32_bootsector_t;

typedef struct {
    uint8_t  name[11];
    uint8_t  attr;
    uint8_t  ntres;
    uint8_t  crt_time_tenth;
    uint16_t crt_time;
    uint16_t crt_date;
    uint16_t last_access_date;
    uint16_t first_cluster_high;
    uint16_t write_time;
    uint16_t write_date;
    uint16_t first_cluster_low;
    uint32_t file_size;
} __attribute__((packed)) fat32_direntry_t;

typedef struct {
    uint8_t order;        // ordem da entrada, bit 6 = última entrada
    uint16_t name1[5];    // primeiros 5 chars Unicode
    uint8_t attr;         // deve ser 0x0F para LFN
    uint8_t type;         // sempre 0
    uint8_t checksum;     // checksum da entrada 8.3
    uint16_t name2[6];    // próximos 6 chars Unicode
    uint16_t first_cluster; // sempre 0 para LFN
    uint16_t name3[2];    // últimos 2 chars Unicode
} __attribute__((packed)) fat32_lfn_entry_t;


// ----------------------------------------
// FAT32 Driver
// ----------------------------------------
typedef struct {
    fat32_bootsector_t bs;
    uint32_t lba_start;   // LBA da partição
    uint32_t fat_start;   // LBA da FAT
    uint32_t data_start;  // LBA da Data Region
} fat32_t;

fat32_t fs;



// Inicializa FAT32 a partir do LBA da partição
void fat32_init(uint32_t partition_lba) {
    fs.lba_start = partition_lba;
    uint8_t buf[512];
    ide_read_sector(partition_lba, buf);
    fs.bs = *(fat32_bootsector_t*)buf;

    fs.fat_start  = fs.lba_start + fs.bs.reserved_sectors;
    fs.data_start = fs.fat_start + fs.bs.num_fats * fs.bs.fat_size_32;
}

// Converte cluster para LBA
uint32_t cluster_to_lba(uint32_t cluster) {
    return fs.data_start + (cluster - 2) * fs.bs.sectors_per_cluster;
}

// Lê entrada FAT
uint32_t get_next_cluster(uint32_t cluster) {
    uint32_t fat_offset = cluster * 4;
    uint32_t fat_sector = fs.fat_start + (fat_offset / fs.bs.bytes_per_sector);
    uint32_t offset_in_sector = fat_offset % fs.bs.bytes_per_sector;

    uint8_t buf[512];
    ide_read_sector(fat_sector, buf);

    uint32_t next = *(uint32_t*)&buf[offset_in_sector];
    return next & 0x0FFFFFFF; // 28 bits usados
}

// Lista arquivos de um diretório
void fat32_list_dir_and_print(uint32_t cluster) {
    uint8_t buf[512];
    while(cluster < 0x0FFFFFF8) {
        uint32_t lba = cluster_to_lba(cluster);
        for(uint8_t sec=0; sec<fs.bs.sectors_per_cluster; sec++) {
            ide_read_sector(lba + sec, buf);
            fat32_direntry_t* entries = (fat32_direntry_t*)buf;

            for(int i=0; i<16; i++) {
                if(entries[i].name[0]==0x00) return;
                if((entries[i].attr & 0x0F) == 0x0F) continue; // LFN
                if(entries[i].name[0] == 0xE5) continue; // excluído

                // imprime nome
                char fname[13];
                for(int j=0;j<11;j++) fname[j] = entries[i].name[j];
                fname[11] = 0;
                print(fname);
                print(" -> ");

                // lê e imprime conteúdo do arquivo
                uint32_t cluster_start = (entries[i].first_cluster_high<<16) | entries[i].first_cluster_low;
                uint32_t size = entries[i].file_size;
                uint8_t filebuf[4096];
                if(size > 4096) size = 4096;
                fat32_read_file(cluster_start, filebuf, size);

                for(uint32_t j=0; j<size; j++) {
                    char c = filebuf[j];
                    if(c < 32 || c > 126) c = '.';
                    print_char(c);
                }
                print("\n");
            }
        }
        cluster = get_next_cluster(cluster);
    }
}


// Lê arquivo cluster a cluster
void fat32_read_file(uint32_t first_cluster, uint8_t* out_buf, uint32_t size) {
    uint32_t cluster = first_cluster;
    uint32_t offset = 0;
    uint8_t buf[512];

    while (cluster < 0x0FFFFFF8 && offset < size) {
        uint32_t lba = cluster_to_lba(cluster);
        for (uint8_t sec = 0; sec < fs.bs.sectors_per_cluster && offset < size; sec++) {
            ide_read_sector(lba + sec, buf);
            uint32_t to_copy = (size - offset) < 512 ? (size - offset) : 512;
            for (uint32_t i = 0; i < to_copy; i++) {
                out_buf[offset++] = buf[i];
            }
        }
        cluster = get_next_cluster(cluster);
    }
}

// Lê e imprime um arquivo FAT32 seguro
void cat_file(fat32_direntry_t* entry) {
    uint32_t cluster = (entry->first_cluster_high << 16) | entry->first_cluster_low;
    uint32_t size = entry->file_size;
    uint32_t offset = 0;

    uint8_t buf[512]; // buffer de leitura por setor

    while(cluster < 0x0FFFFFF8 && offset < size) {
        uint32_t lba = cluster_to_lba(cluster);

        // lê cada setor do cluster
        for(uint8_t sec=0; sec<fs.bs.sectors_per_cluster && offset<size; sec++) {
            ide_read_sector(lba+sec, buf);

            uint32_t to_copy = (size - offset) < 512 ? (size - offset) : 512;

            // imprime ASCII seguro
            for(uint32_t i=0; i<to_copy; i++) {
                char c = buf[i];
                if(c < 32 || c > 126) c = '.';
                print_char(c); // sua função fbcon_putc()
            }

            offset += to_copy;
        }

        cluster = get_next_cluster(cluster);
    }

    print("\n"); // pula linha ao final
}

// Recebe sequência de entradas LFN e converte em string ASCII
void lfn_to_string(fat32_lfn_entry_t* lfn_entries, int count, char* out) {
    int pos = 0;

    for(int i = count-1; i >= 0; i--) { // ordem invertida
        fat32_lfn_entry_t* e = &lfn_entries[i];

        uint16_t* chars[] = { e->name1, e->name2, e->name3 };
        int lens[] = {5,6,2};

        for(int part=0; part<3; part++) {
            for(int j=0; j<lens[part]; j++) {
                uint16_t c = chars[part][j];
                if(c == 0x0000 || c == 0xFFFF) continue;
                if(pos<255) out[pos++] = (c < 128 ? (char)c : '.'); // ASCII seguro
            }
        }
    }

    out[pos] = 0; // termina string
}

void cat_file_lfn_2(fat32_direntry_t* dir_entries, int entry_count) {
    fat32_lfn_entry_t lfn_stack[20]; // suporte até 20 entradas LFN
    int lfn_count = 0;

    for(int i=0; i<entry_count; i++) {
        if(dir_entries[i].name[0] == 0x00)
            return 1;  // fim real do diretório

        if(dir_entries[i].name[0] == 0xE5)
            continue;

        if(dir_entries[i].attr & 0x08)
            continue;

        if((dir_entries[i].attr & 0x0F) == 0x0F) {
            // é LFN, armazena
            lfn_stack[lfn_count++] = *(fat32_lfn_entry_t*)&dir_entries[i];
        } else {
            // é entrada normal (arquivo ou dir)
            char fname[256];

            if(lfn_count > 0) {
                // converte LFN armazenado
                lfn_to_string(lfn_stack, lfn_count, fname);
                lfn_count = 0;
            } else {
                // converte 8.3 normal
                int j=0;
                for(j=0;j<8;j++) {
                    if(dir_entries[i].name[j]==' ') break;
                    fname[j] = dir_entries[i].name[j];
                }
                // extensão
                if(dir_entries[i].name[8] != ' ') {
                    fname[j++] = '.';
                    for(int k=8;k<11;k++) {
                        if(dir_entries[i].name[k]==' ') break;
                        fname[j++] = dir_entries[i].name[k];
                    }
                }
                fname[j]=0;
            }

            print(fname);
            print(" -> ");

            // lê conteúdo do arquivo
            uint32_t cluster_start = (dir_entries[i].first_cluster_high<<16) | dir_entries[i].first_cluster_low;
            uint32_t size = dir_entries[i].file_size;

            uint32_t offset = 0;
            uint8_t buf[512];

            while(cluster_start < 0x0FFFFFF8 && offset<size) {
                uint32_t lba = cluster_to_lba(cluster_start);

                for(uint8_t sec=0; sec<fs.bs.sectors_per_cluster && offset<size; sec++) {
                    ide_read_sector(lba+sec, buf);
                    uint32_t to_copy = (size-offset) < 512 ? (size-offset) : 512;

                    for(uint32_t b=0;b<to_copy;b++) {
                        char c = buf[b];
                        if(c<32 || c>126) c='.';
                        print_char(c);
                    }
                    offset += to_copy;
                }

                cluster_start = get_next_cluster(cluster_start);
            }

            print("\n");
        }
    }
}

// ----------------------------------------
// Lê e imprime arquivo FAT32 dado path /dir/sub/file.txt
// Sem strtok_r ou libc
// ----------------------------------------
void fat32_cat_file_by_path_manual(const char* path) {
    uint32_t cluster = fs.bs.root_cluster; // começa no root
    const char* start = path;

    while(*start) {
        // pula '/' inicial
        while(*start == '/') start++;

        // pega próximo token
        char token[256];
        int tpos = 0;
        while(*start && *start != '/') {
            token[tpos++] = *start++;
        }
        token[tpos] = 0;

        if(tpos == 0) break; // caminho vazio

        // procura token no diretório atual
        uint8_t buf[512];
        int found = 0;
        uint32_t cluster_iter = cluster;

        while(cluster_iter < 0x0FFFFFF8 && !found) {
            uint32_t lba = cluster_to_lba(cluster_iter);

            for(uint8_t sec=0; sec<fs.bs.sectors_per_cluster; sec++) {
                ide_read_sector(lba + sec, buf);
                fat32_direntry_t* entries = (fat32_direntry_t*)buf;

                for(int i=0;i<16;i++) {
                    if(entries[i].name[0]==0x00) break;
                    if(entries[i].name[0]==0xE5) continue;
                    if((entries[i].attr & 0x08) || (entries[i].attr & 0x0F)==0x0F) continue;

                    char fname[256];
                    int j;
                    for(j=0;j<8;j++){ if(entries[i].name[j]==' ') break; fname[j]=entries[i].name[j]; }
                    if(entries[i].name[8]!=' '){ fname[j++]='.'; for(int k=8;k<11;k++){ if(entries[i].name[k]==' ') break; fname[j++]=entries[i].name[k]; } }
                    fname[j]=0;

                    if(strcmp(fname, token)==0) {
                        cluster = (entries[i].first_cluster_high << 16) | entries[i].first_cluster_low;

                        if(*start == 0) {
                            // arquivo final
                            uint32_t size = entries[i].file_size;
                            uint32_t offset = 0;
                            uint8_t filebuf[512];

                            while(cluster < 0x0FFFFFF8 && offset<size) {
                                uint32_t lba_file = cluster_to_lba(cluster);
                                for(uint8_t s=0; s<fs.bs.sectors_per_cluster && offset<size; s++) {
                                    ide_read_sector(lba_file+s, filebuf);
                                    uint32_t to_copy = (size-offset)<512?(size-offset):512;
                                    for(uint32_t b=0;b<to_copy;b++){
                                        char c = filebuf[b];
                                        if(c<32||c>126)c='.';
                                        print_char(c);
                                    }
                                    offset+=to_copy;
                                }
                                cluster = get_next_cluster(cluster);
                            }
                            print("\n");
                            return;
                        }

                        found = 1;
                        break;
                    }
                }
            }

            if(!found) cluster_iter = get_next_cluster(cluster_iter);
        }

        if(!found) {
            print("Arquivo ou diretório não encontrado: ");
            print(token);
            print("\n");
            return;
        }
    }
}

int str_equal_ci(const char* a, const char* b) {
    while(*a && *b) {
        char ca = *a >= 'a' && *a <= 'z' ? *a - 32 : *a;
        char cb = *b >= 'a' && *b <= 'z' ? *b - 32 : *b;
        if(ca != cb) return 0;
        a++; b++;
    }
    return *a==0 && *b==0;
}

// Converte LFN entries em string ASCII segura
void lfn_to_ascii(fat32_lfn_entry_t* lfn_entries, int count, char* out) {
    int pos=0;
    for(int i=count-1;i>=0;i--) {
        fat32_lfn_entry_t* e = &lfn_entries[i];
        uint16_t* parts[] = { e->name1, e->name2, e->name3 };
        int lens[] = {5,6,2};
        for(int p=0;p<3;p++){
            for(int j=0;j<lens[p];j++){
                uint16_t c = parts[p][j];
                if(c==0x0000||c==0xFFFF) continue;
                if(pos<255) out[pos++]=(c<128?(char)c:'.');
            }
        }
    }
    out[pos]=0;
}

// Lê arquivo cluster a cluster
void read_file_clusters(uint32_t first_cluster, uint32_t size) {
    uint32_t cluster = first_cluster;
    uint32_t offset = 0;
    uint8_t buf[512];

    while(cluster < 0x0FFFFFF8 && offset<size) {
        uint32_t lba = cluster_to_lba(cluster);
        for(uint8_t s=0;s<fs.bs.sectors_per_cluster && offset<size;s++){
            ide_read_sector(lba+s, buf);
            uint32_t to_copy = (size-offset)<512?(size-offset):512;
            for(uint32_t i=0;i<to_copy;i++){
                char c = buf[i];
                if(c<32||c>126)c='.';
                print_char(c);
            }
            offset+=to_copy;
        }
        cluster = get_next_cluster(cluster);
    }
    print("\n");
}

// Busca entrada de diretório pelo nome (LFN + 8.3)
int find_dir_entry(uint32_t dir_cluster, const char* token, fat32_direntry_t* out_entry) {
    uint8_t buf[512];
    fat32_lfn_entry_t lfn_stack[MAX_LFN_ENTRIES];
    int lfn_count = 0;

    while(dir_cluster < 0x0FFFFFF8) {
        uint32_t lba = cluster_to_lba(dir_cluster);
        for(uint8_t sec=0;sec<fs.bs.sectors_per_cluster;sec++){
            ide_read_sector(lba+sec, buf);
            fat32_direntry_t* entries = (fat32_direntry_t*)buf;

            for(int i=0;i<16;i++){
                if(entries[i].name[0]==0x00) return 0; // fim do dir
                if(entries[i].name[0]==0xE5) continue; // excluído
                if((entries[i].attr&0x08)) continue; // volume label
                if((entries[i].attr&0x0F)==0x0F){
                    if(lfn_count<MAX_LFN_ENTRIES) lfn_stack[lfn_count++]=*(fat32_lfn_entry_t*)&entries[i];
                    continue;
                }

                // Nome ASCII
                char fname[256];
                if(lfn_count>0){
                    lfn_to_ascii(lfn_stack, lfn_count, fname);
                    lfn_count=0;
                } else {
                    int j=0;
                    for(j=0;j<8 && entries[i].name[j]!=' ';j++) fname[j]=entries[i].name[j];
                    if(entries[i].name[8]!=' '){ fname[j++]='.'; for(int k=8;k<11 && entries[i].name[8+k]!=' ';k++) fname[j++]=entries[i].name[8+k]; }
                    fname[j]=0;
                }

                if(str_equal_ci(fname, token)){
                    *out_entry = entries[i];
                    return 1;
                }
            }
        }
        dir_cluster = get_next_cluster(dir_cluster);
    }
    return 0;
}

// Lê arquivo a partir de path
void fat32_cat_file_by_path_full(const char* path) {
    uint32_t cluster = fs.bs.root_cluster; // start root
    const char* p = path;

    while(*p){
        // pula '/'
        while(*p=='/') p++;
        if(!*p) break;

        char token[MAX_TOKEN_LEN];
        int tpos=0;
        while(*p && *p!='/') token[tpos++]=*p++;
        token[tpos]=0;

        // trata '.' e '..'
        if(str_equal_ci(token,".")) continue;
        if(str_equal_ci(token,"..")){
            // simplificação: para root, permanece root
            cluster = fs.bs.root_cluster; 
            continue;
        }

        fat32_direntry_t entry;
        if(!find_dir_entry(cluster, token, &entry)){
            print("Não encontrado: ");
            print(token);
            print("\n");
            return;
        }

        // se for arquivo final (último token)
        if(*p==0){
            uint32_t first = (entry.first_cluster_high<<16)|entry.first_cluster_low;
            read_file_clusters(first, entry.file_size);
            return;
        }

        // é diretório: pega cluster
        cluster = (entry.first_cluster_high<<16)|entry.first_cluster_low;
    }
}

// ----------------------------------------
// Lê arquivo do FAT32 pelo path para um buffer
// ----------------------------------------
uint32_t fat32_read_file_by_path(const char* path, uint8_t* out_buf, uint32_t bufsize) {
    uint32_t cluster = fs.bs.root_cluster; // começa na raiz
    const char* p = path;
    uint32_t total_read = 0;

    while(*p){
        // pula '/'
        while(*p=='/') p++;
        if(!*p) break;

        char token[MAX_TOKEN_LEN];
        int tpos = 0;
        while(*p && *p != '/') token[tpos++] = *p++;
        token[tpos] = 0;

        // trata '.' e '..'
        if(str_equal_ci(token,".")) continue;
        if(str_equal_ci(token,"..")){
            cluster = fs.bs.root_cluster; // simplificação: volta para root
            continue;
        }

        fat32_direntry_t entry;
        if(!find_dir_entry(cluster, token, &entry)){
            print("Não encontrado: ");
            print(token);
            print("\n");
            return 0; // arquivo não encontrado
        }

        // se é o último token: arquivo final
        if(*p==0){
            uint32_t first = (entry.first_cluster_high<<16) | entry.first_cluster_low;
            uint32_t to_read = entry.file_size;
            if(to_read > bufsize) to_read = bufsize;
            uint32_t offset = 0;
            uint32_t curr_cluster = first;
            uint8_t sector_buf[512];

            while(curr_cluster < 0x0FFFFFF8 && offset < to_read){
                uint32_t lba = cluster_to_lba(curr_cluster);
                for(uint8_t s=0;s<fs.bs.sectors_per_cluster && offset<to_read;s++){
                    ide_read_sector(lba+s, sector_buf);
                    uint32_t copy_bytes = (to_read - offset) < 512 ? (to_read - offset) : 512;
                    for(uint32_t i=0;i<copy_bytes;i++){
                        out_buf[offset++] = sector_buf[i];
                    }
                }
                curr_cluster = get_next_cluster(curr_cluster);
            }
            total_read = offset;
            return total_read; // retorna quantidade lida
        }

        // se for diretório
        cluster = (entry.first_cluster_high<<16) | entry.first_cluster_low;
    }

    return 0; // caminho inválido
}
