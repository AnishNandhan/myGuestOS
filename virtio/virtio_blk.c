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
#define MAX_QUEUE_SIZE 8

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
    uint32_t queue_dec_low;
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

struct queue_desc {
    uint32_t num_queues;
    uint32_t queue_sizes[MAX_QUEUE_SIZE];
};

typedef struct {
    struct virtio_mmio_device_registers regs;
    struct virtio_blk_config config;
    struct queue_desc queues;
} virtio_blk_device;

uint32_t blk_size = 512;
uint8_t in_order = 0;
uint64_t dev_capacity = 0;

struct virtq_desc desc[MAX_NUM_QUEUE][MAX_QUEUE_SIZE];
struct virtq_avail avail[MAX_NUM_QUEUE][MAX_QUEUE_SIZE];
struct virtq_used used[MAX_NUM_QUEUE][MAX_QUEUE_SIZE];

struct virtq queue[MAX_NUM_QUEUE];

// TODO: make this to support all virtio devices
// Right now it takes blk devices only as input
void write_virtio_device_status(uint32_t val, virtio_blk_device *dev) {
    uint32_t status = read_u32_from_mem(&dev->regs.status);
    status = (val == VIRTIO_STATUS_RESET) ? 0 : (status | val);
    write_u32_to_mem(status, (uint64_t)&dev->regs.status);
}

int read_block(uint8_t *block) {

}

int write_block() {

}

int feature_negotiation(virtio_blk_device *dev) {
    dev_capacity = read_u64_from_mem(&dev->config.capacity);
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
        in_order = 1;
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
    //uint32_t i = 0;
    //while (1) {
    //    i++;
    //}
    write_u32_to_mem(0, &dev->regs.queue_sel);
    // TODO: Decide what to do if queue is not ready
    if (read_u32_from_mem(&dev->regs.queue_ready) != 0) {
        print_str_to_uart("Queue 0 not ready.\n");
        return -1;
    }
    // Stop checking for queues if QueueNumMax returns 0
    if (!read_u32_from_mem(&dev->regs.queue_num_max)) {
        print_char_to_uart("Queue 0 not available.\n");
        return -1;
    }

    queue[0].num = 0;
    queue[0].desc = desc[0];
    queue[0].avail = avail[0];
    queue[0].used = used[0];

    write_u32_to_mem(1, &dev->regs.queue_num);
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
    
    // write_virtio_device_status(VIRTIO_STATUS_DRIVER_OK, blk_dev);

exit:
    if (rc) {
        write_virtio_device_status(VIRTIO_STATUS_FAILED, blk_dev);
    }
    return rc;
}
