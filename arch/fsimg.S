.section .data
.global fsimg_start
.global fsimg_end

fsimg_start:
    .incbin "../Image/disk.img"
fsimg_end: