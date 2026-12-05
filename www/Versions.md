# QtJambi Versions and Compatibility

The following table shows the incarnations of QtJambi and their relation to Qt.

A QtJambi release is published as specific source code tag. QtJambi is always based upon the latest Qt release with backward compatibility to Qt LTS versions.
The patch number always increases with the new release. Different QtJambi versions in the same row represent builds against different Qt versions but based upon the same source code.

| Release |  Source Tag       |                                    Qt 6.12 |                                    Qt 6.11 |                                    Qt 6.10 |                                     Qt 6.9 |                                     Qt 6.8 |
| ------- | ----------------- | ------------------------------------------ | ------------------------------------------ | ------------------------------------------ | ------------------------------------------ | ------------------------------------------ |
|      36 | v6.12.1           |                             6.12.1         | <span style="color:#EEEEEE">6.11.4¹</span> | <span style="color:#EEEEEE">6.10.7¹</span> | <span style="color:#EEEEEE">6.9.10¹</span> |                             6.8.13         |
|      35 | v6.12.0           |                             6.12.0         |                             6.11.3         | <span style="color:#EEEEEE">6.10.6¹</span> | <span style="color:#EEEEEE">6.9.9¹</span>  |                             6.8.12         |
|      34 | v6.11.2           |                                            |                             6.11.2         | <span style="color:#EEEEEE">6.10.5¹</span> | <span style="color:#EEEEEE">6.9.8¹</span>  |                             6.8.11         |
|      33 | v6.11.1           |                                            |                             6.11.1         | <span style="color:#EEEEEE">6.10.4¹</span> | <span style="color:#EEEEEE">6.9.7¹</span>  |                             6.8.10         |
|      32 | v6.11.0           |                                            |                             6.11.0         |                             6.10.3         | <span style="color:#EEEEEE">6.9.6¹</span>  |                             6.8.9          |
|      31 | v6.10.2           |                                            |                                            |                             6.10.2         | <span style="color:#EEEEEE">6.9.5¹</span>  |                             6.8.8          |
|      30 | v6.10.1           |                                            |                                            |                             6.10.1         | <span style="color:#EEEEEE">6.9.4¹</span>  |                             6.8.7          |
|      29 | v6.10.0 / v6.9.3  |                                            |                                            |                             6.10.0         |                             6.9.3          |                             6.8.6          |
|      28 | v6.9.2            |                                            |                                            |                                            |                             6.9.2          |                             6.8.5          |
|      27 | v6.9.1            |                                            |                                            |                                            |                             6.9.1          |                             6.8.4          |
|      26 | v6.9.0 / v6.8.3   |                                            |                                            |                                            |                             6.9.0          |                             6.8.3          |
|      25 | v6.8.2            |                                            |                                            |                                            |                                            |                             6.8.2          |
|      24 | v6.8.1            |                                            |                                            |                                            |                                            |                             6.8.1          |
|      23 | v6.8.0 / v6.7.3   |                                            |                                            |                                            |                                            |                             6.8.0          |

¹not published as Maven artifact

## Linux

Following table shows the Linux system requirement of QtJambi builds:

| QtJambi |       6.12 |       6.11 |       6.10 |        6.9 |        6.8 |
|---------|------------|------------|------------|------------|------------|
| x64     | GLIBC_2.35 | GLIBC_2.35 | GLIBC_2.35 | GLIBC_2.29 | GLIBC_2.29 |
| arm64   | GLIBC_2.39 | GLIBC_2.39 | GLIBC_2.35 | GLIBC_2.35 | GLIBC_2.35 |

QtJambi for Linux has been build on Ubuntu 20.04 (GLIBC_2.29) and 22.04 (GLIBC_2.35).