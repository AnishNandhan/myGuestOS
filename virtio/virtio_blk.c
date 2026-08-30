#include "../std.h"
#include "virtio_queue.h"

#define VIRTIO_STATUS_RESET 0
#define VIRTIO_STATUS_ACKNOWLEDGE (1 << 0)
#define VIRTIO_STATUS_DRIVER (1 << 1)
#define VIRTIO_STATUS_DRIVER_OK (1 << 2)
#define VIRTIO_STATUS_FEATURES_OK (1 << 3)
#define VIRTIO_STATUS_DEVICE_NEEDS_RESET (1 << 6)
#define VIRTIO_STATUS_FAILED (1 << 7)

// Virtio Blk Feature Bits
#define VIRTIO_BLK_F_BLK_SIZE (1 << 6)

// Virtio Researved Feature Bits
#define VIRTIO_F_VERSION_1 (1 << 0)
#define VIRTIO_F_IN_ORDER (1 << 3)

#define MAX_NUM_QUEUE 1

#define VIRTIO_BLK_SECTOR_SIZE 512

#define VIRTIO_BLK_T_IN 0
#define VIRTIO_BLK_T_OUT 1
#define VIRTIO_BLK_T_FLUSH 4
#define VIRTIO_BLK_T_GET_ID 8
#define VIRTIO_BLK_T_GET_LIFETIME 10
#define VIRTIO_BLK_T_DISCARD 11
#define VIRTIO_BLK_T_WRITE_ZEROES 13
#define VIRTIO_BLK_T_SECURE_ERASE 14

// Use __attribute__((packed)) to get correct address generation.
// Otherwise compiler is going to align memory and offsets 
// sent to host will be wrong.
struct __attribute__((packed)) virtio_blk_config {
    le64 capacity;
    le32 size_max;
    le32 seg_max;
    struct virtio_blk_geometry {
        le16 cylinders;
        uint8_t heads;
        uint8_t sectors;
    } geometry;
    le32 blk_size;
    struct virtio_blk_topology {
        // # of logical blocks per physical block (log2)
        uint8_t physical_block_exp;
        // offset of first aligned logical block
        uint8_t alignment_offset;
        // suggested minimum I/O size in blocks
        le16 min_io_size;
        // optimal (suggested maximum) I/O size in blocks
        le32 opt_io_size;
    } topology;
    uint8_t writeback;
    uint8_t unused0;
    uint16_t num_queues;
    le32 max_discard_sectors;
    le32 max_discard_seg;
    le32 discard_sector_alignment;
    le32 max_write_zeroes_sectors;
    le32 max_write_zeroes_seg;
    uint8_t write_zeroes_may_unmap;
    uint8_t unused1[3];
    le32 max_secure_erase_sectors;
    le32 max_secure_erase_seg;
    le32 secure_erase_sector_alignment;
};

struct __attribute__((packed)) virtio_mmio_device_registers {
    uint32_t magic_number;
    uint32_t version;
    uint32_t device_id;
    uint32_t vendor_id;
    uint32_t device_features;
    uint32_t device_features_sel;
    uint32_t padding0[2];
    uint32_t driver_features;
    uint32_t driver_features_sel;
    uint32_t padding1[2];
    uint32_t queue_sel;
    uint32_t queue_num_max;
    uint32_t queue_num;
    uint32_t padding2[2];
    uint32_t queue_ready;
    uint32_t padding3[2];
    uint32_t queue_notify;
    uint32_t padding4[3];
    uint32_t interrupt_status;
    uint32_t interrupt_ack;
    uint32_t padding5[2];
    uint32_t status;
    uint32_t padding6[3];
    uint32_t queue_desc_low;
    uint32_t queue_desc_high;
    uint32_t padding7[2];
    uint32_t queue_driver_low;
    uint32_t queue_driver_high;
    uint32_t padding8[2];
    uint32_t queue_device_low;
    uint32_t queue_device_high;
    uint32_t padding9;
    uint32_t shm_sel;
    uint32_t shm_len_low;
    uint32_t shm_len_high;
    uint32_t shm_base_low;
    uint32_t shm_base_high;
    uint32_t queue_reset;
    uint32_t padding10[14];
    uint32_t config_generation;
};

struct __attribute__((packed))  virtio_blk_req_hdr {
    le32 type;
    le32 reserved;
    le64 sector;
};

struct __attribute__((packed)) virtio_blk_req {
    struct virtio_blk_req_hdr hdr;
    uint8_t status;
};

struct queue_desc {
    uint32_t num_queues;
    uint32_t queue_sizes[MAX_NUM_QUEUE];
    struct virtq queues[MAX_NUM_QUEUE];
};

typedef struct {
    struct virtio_mmio_device_registers regs;
    struct virtio_blk_config config;
} virtio_blk_device;

uint32_t blk_size = 512;

struct virtq_desc desc[MAX_NUM_QUEUE][MAX_QUEUE_SIZE];
struct virtq_avail avail[MAX_NUM_QUEUE];
struct virtq_used used[MAX_NUM_QUEUE];

struct virtq queue[MAX_NUM_QUEUE];

struct queue_desc q_desc;

uint16_t curr_desc = 0;

struct virtio_blk_req read_req, write_req;

volatile int virtio_device_done = 0;

// TODO: make this to support all virtio devices
// Right now it takes blk devices only as input
void write_virtio_device_status(uint32_t val, virtio_blk_device *dev) {
    uint32_t status = read_u32_from_mem(&dev->regs.status);
    status = (val == VIRTIO_STATUS_RESET) ? 0 : (status | val);
    write_u32_to_mem(status, (uint64_t)&dev->regs.status);
}

void handle_device_interrupt(void *addr) {
    virtio_blk_device *dev = (virtio_blk_device *)addr;
    uint32_t interrupt_status = dev->regs.interrupt_status;

    if (interrupt_status & 0x1) {
        virtio_device_done = 1;
    }

    write_u32_to_mem(interrupt_status, (uint64_t)&dev->regs.interrupt_ack);
}

int read_sector(virtio_blk_device *dev, uint64_t sector, uint8_t *buffer) {
    read_req.hdr.type = VIRTIO_BLK_T_IN;
    read_req.hdr.sector = sector;
    uint16_t orig_idx = curr_desc;
    // Fill 3 descriptors
    // Virtio Blk request header
    desc[0][curr_desc].addr = &read_req.hdr;
    desc[0][curr_desc].len = sizeof(struct virtio_blk_req_hdr);
    desc[0][curr_desc].flags = VIRTQ_DESC_F_NEXT;
    desc[0][curr_desc].next = curr_desc + 1;   // TODO: Check for overflows and overwrites
    curr_desc++;

    // Virtio Blk request data
    desc[0][curr_desc].addr = (uint64_t)buffer;
    desc[0][curr_desc].len = VIRTIO_BLK_SECTOR_SIZE;
    desc[0][curr_desc].flags = VIRTQ_DESC_F_WRITE | VIRTQ_DESC_F_NEXT;
    desc[0][curr_desc].next = curr_desc + 1;
    curr_desc++;

    // Virtio Blk request status
    desc[0][curr_desc].addr = &read_req.status;
    desc[0][curr_desc].len = sizeof(uint8_t);
    desc[0][curr_desc].flags = VIRTQ_DESC_F_WRITE;
    desc[0][curr_desc].next = 0xffff;
    curr_desc++;

    avail[0].ring[avail[0].idx] = orig_idx; 
    avail[0].idx++;

    if (!(used[0].flags & VIRTQ_USED_F_NO_NOTIFY)) {
        write_u32_to_mem(0, &dev->regs.queue_sel);
        write_u32_to_mem(0, &dev->regs.queue_notify);
    }

    // Poll on read_done
    while (!virtio_device_done) {}

    print_str_to_uart("Done interrupt received.\n");

    // Reset done flag
    virtio_device_done = 0;

    if (read_req.status) {
        return -1;
    }

    struct virtq_used_elem used_elem = used[0].ring[used[0].idx - 1];

    // Trivial verification
    if (used_elem.id != orig_idx || used_elem.len != VIRTIO_BLK_SECTOR_SIZE + 1) {
        return -1;
    }

    return 0;
}

int write_block(virtio_blk_device *dev, uint64_t sector) {

}

int feature_negotiation(virtio_blk_device *dev) {
    uint32_t device_features = 0, supported_features = 0;
    // Check lower 32 bits
    write_u32_to_mem(0, (uint64_t)&dev->regs.device_features_sel);
    device_features = read_u32_from_mem(&dev->regs.device_features);

    // TODO: verify the features
    if (device_features & VIRTIO_BLK_F_BLK_SIZE) {
        blk_size = dev->config.blk_size;
        supported_features |= VIRTIO_BLK_F_BLK_SIZE;
    }

    write_u32_to_mem(0, (uint64_t)&dev->regs.driver_features_sel);
    write_u32_to_mem(supported_features, (uint64_t)&dev->regs.driver_features);

    // Check upper 32 bits
    write_u32_to_mem(1, (uint64_t)&dev->regs.device_features_sel);
    device_features = read_u32_from_mem(&dev->regs.device_features);
    
    supported_features = 0;

    // TODO: verify the features
    if (device_features & VIRTIO_F_VERSION_1) {
        supported_features |= VIRTIO_F_VERSION_1;
    }

    if (device_features & VIRTIO_F_IN_ORDER) {
        supported_features |= VIRTIO_F_IN_ORDER;
    }

    write_u32_to_mem(1, (uint64_t)&dev->regs.driver_features_sel);
    write_u32_to_mem(supported_features, (uint64_t)&dev->regs.driver_features);

    return 0;
}

// We can have m queues and n elements in each queue
// In this implementation, we'll have
// m = 1 and n = 8
int virtqueue_initialization(virtio_blk_device *dev) {
    uint32_t i;
    for (i = 0; i < MAX_NUM_QUEUE; i++) {
        write_u32_to_mem(i, &dev->regs.queue_sel);

        // TODO: Decide what to do if queue is not ready
        if (read_u32_from_mem(&dev->regs.queue_ready) != 0) {
            print_str_to_uart("Queue not ready.\n");
            break;
        }

        uint32_t queue_size;
        // Stop checking for queues if QueueNumMax returns 0
        if ((queue_size = read_u32_from_mem(&dev->regs.queue_num_max)) == 0) {
            print_char_to_uart("Queue not available.\n");
            break;
        }
        queue_size = queue_size <= MAX_QUEUE_SIZE ? queue_size : MAX_QUEUE_SIZE;
        queue[i].num = i;
        write_zero_mem(desc[i], queue_size * 16);
        queue[i].desc = desc[i];
        write_zero_mem(&avail[i], 6 + (queue_size * 2));
        queue[i].avail = &avail[i];
        write_zero_mem(&used[i], 6 + (queue_size * 8));
        queue[i].used = &used[i];
        write_u32_to_mem(queue_size, &dev->regs.queue_num);

        // Write to queue high/low registers
        write_u32_to_mem((uint32_t)((uint64_t)desc[i] & 0xffffffff), &dev->regs.queue_desc_low);
        write_u32_to_mem((uint32_t)((uint64_t)desc[i] >> 32), &dev->regs.queue_desc_high);
        
        write_u32_to_mem((uint32_t)((uint64_t)&avail[i] & 0xfffffffff), &dev->regs.queue_driver_low);
        write_u32_to_mem((uint32_t)((uint64_t)&avail[i] >> 32), &dev->regs.queue_driver_high);
        
        write_u32_to_mem((uint32_t)((uint64_t)&used[i] & 0xffffffff), &dev->regs.queue_device_low);
        write_u32_to_mem((uint32_t)((uint64_t)&used[i] >> 32), &dev->regs.queue_device_high);
        
        // Write 1 to QueueReady
        write_u32_to_mem(1, &dev->regs.queue_ready);
    }

    return i == 0 ? -1 : 0;
}

int init_virtio_blk_mmio_device(void *addr) {
    volatile virtio_blk_device *blk_dev = (virtio_blk_device*)addr;

    int rc = 0;
    if (read_u32_from_mem(&blk_dev->regs.magic_number) != 0x74726976) {
        rc = -1;
        goto exit;
    }

    if (read_u32_from_mem(&blk_dev->regs.version) != 0x2) {
        rc = -1;
        goto exit;
    }

    if (read_u32_from_mem(&blk_dev->regs.device_id) != 0x2) {
        rc = -1;
        goto exit;
    }

    write_virtio_device_status(VIRTIO_STATUS_RESET, blk_dev);

    while (read_u32_from_mem(&blk_dev->regs.status)) {}

    print_str_to_uart("Device reset complete detected.\n");

    write_virtio_device_status(VIRTIO_STATUS_ACKNOWLEDGE, blk_dev);

    write_virtio_device_status(VIRTIO_STATUS_DRIVER, blk_dev);

    rc = feature_negotiation(blk_dev);
    if (rc) {
        goto exit;
    }

    write_virtio_device_status(VIRTIO_STATUS_FEATURES_OK, blk_dev);

    if (!(read_u32_from_mem(&blk_dev->regs.status) & VIRTIO_STATUS_FEATURES_OK)) {
        rc = -1;
        goto exit;
    }

    rc = virtqueue_initialization(blk_dev);
    if (rc) {
        goto exit;
    }
    
    // write_virtio_device_status(VIRTIO_STATUS_DRIVER_OK, blk_dev);

exit:
    if (rc) {
        write_virtio_device_status(VIRTIO_STATUS_FAILED, blk_dev);
    }
    return rc;
}
