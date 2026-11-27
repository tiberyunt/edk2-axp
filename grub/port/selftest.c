/* Alpha compiler-runtime validation inside the real GRUB guest.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <grub/command.h>
#include <grub/misc.h>
#include <grub/setjmp.h>
#include <grub/time.h>
struct vector {
    grub_uint64_t a, b, q, r;
};
static const struct vector u64[] = {
    {0x0ULL, 0x1ULL, 0x0ULL, 0x0ULL},
    {0x1ULL, 0x1ULL, 0x1ULL, 0x0ULL},
    {0xffffffffffffffffULL, 0x1ULL, 0xffffffffffffffffULL, 0x0ULL},
    {0xffffffffffffffffULL, 0xffffffffffffffffULL, 0x1ULL, 0x0ULL},
    {0x1ULL, 0xffffffffffffffffULL, 0x0ULL, 0x1ULL},
    {0x8000000000000000ULL, 0x3ULL, 0x2aaaaaaaaaaaaaaaULL, 0x2ULL},
    {0xffffffffffffffffULL, 0x3ULL, 0x5555555555555555ULL, 0x0ULL},
    {0x8000000000000000ULL, 0xffffffffffffffffULL, 0x0ULL, 0x8000000000000000ULL},
    {0xfffffffffffffffeULL, 0x8000000000000000ULL, 0x1ULL, 0x7ffffffffffffffeULL},
    {0x5c8aca16dea5f1f5ULL, 0xce66c15332f674c5ULL, 0x0ULL, 0x5c8aca16dea5f1f5ULL},
    {0xb84c8f598dc79e51ULL, 0x787c8dd521f18a02ULL, 0x1ULL, 0x3fd001846bd6144fULL},
    {0x938edd1728ea6d95ULL, 0x397265e69e6f1ac6ULL, 0x2ULL, 0x20aa1149ec0c3809ULL},
    {0xbaeff35c63a3e678ULL, 0x52604e46ee71aa33ULL, 0x2ULL, 0x162f56ce86c09212ULL},
    {0xbecce5021dbd451dULL, 0xe391ff86af47f206ULL, 0x0ULL, 0xbecce5021dbd451dULL},
    {0x6e92916f581d4706ULL, 0x56ac3b9d289b7e29ULL, 0x1ULL, 0x17e655d22f81c8ddULL},
    {0x37f43dd57ff068f6ULL, 0x623d4352b0bb2009ULL, 0x0ULL, 0x37f43dd57ff068f6ULL},
    {0x4b235300d698ae7dULL, 0xfbd3b1ddb706cd57ULL, 0x0ULL, 0x4b235300d698ae7dULL},
    {0xf39bc441f6e21c6eULL, 0x8bbba645ecf327f5ULL, 0x1ULL, 0x67e01dfc09eef479ULL},
    {0x5c312e5f35d0c68dULL, 0x32c3ad6d52cdc220ULL, 0x1ULL, 0x296d80f1e303046dULL},
    {0x320d735e6d9ad98cULL, 0x1d8c2bc747df8ed8ULL, 0x1ULL, 0x1481479725bb4ab4ULL},
    {0x50d31da85df1dcc0ULL, 0xde4d08bf17222684ULL, 0x0ULL, 0x50d31da85df1dcc0ULL},
    {0xda70d432ae02d868ULL, 0xf0d422bc55f904ULL, 0xe8ULL, 0x3094b800192cc8ULL},
    {0xf92da60ad4585cfaULL, 0xb6ece08dda813070ULL, 0x1ULL, 0x4240c57cf9d72c8aULL},
    {0x6c6190926352d0a1ULL, 0xf6234348ebdaba06ULL, 0x0ULL, 0x6c6190926352d0a1ULL},
    {0xec14d677c5dffb30ULL, 0x8b7ded322b9bff7aULL, 0x1ULL, 0x6096e9459a43fbb6ULL},
    {0x399a7eb311e127c9ULL, 0xadff61ce2eaa6ce1ULL, 0x0ULL, 0x399a7eb311e127c9ULL},
    {0x6258c0217447184bULL, 0x69ce26137671002dULL, 0x0ULL, 0x6258c0217447184bULL},
    {0xf4ab0928c562f56aULL, 0xf54e9f0b1dfc6783ULL, 0x0ULL, 0xf4ab0928c562f56aULL},
    {0xb1fdea11b6d2a63bULL, 0x69ce0788c23f25f4ULL, 0x1ULL, 0x482fe288f4938047ULL},
    {0xd6543018f214ddcdULL, 0x596ff033cb8ed48ULL, 0x26ULL, 0x1ea559deea1a51dULL},
    {0xd02f71d7c2d391b3ULL, 0x572d75cd46adbccfULL, 0x2ULL, 0x21d4863d35781815ULL},
    {0x2d12a91e2e74ad32ULL, 0x5a8aa94c41a896adULL, 0x0ULL, 0x2d12a91e2e74ad32ULL},
    {0x5048b2aa3a3b2754ULL, 0xfb2eb82ef18a0432ULL, 0x0ULL, 0x5048b2aa3a3b2754ULL},
    {0x5093e4df5d86f16eULL, 0xd4f8721332de74c7ULL, 0x0ULL, 0x5093e4df5d86f16eULL},
    {0xd87bd70d649e9b38ULL, 0x9d215a328be62384ULL, 0x1ULL, 0x3b5a7cdad8b877b4ULL},
    {0x73b3278e440529deULL, 0xd6faf664d1a2ab75ULL, 0x0ULL, 0x73b3278e440529deULL},
    {0x102d335b9be4c0eULL, 0xb08d57937f732389ULL, 0x0ULL, 0x102d335b9be4c0eULL},
    {0x3c86426103ca74b8ULL, 0xf7dddc6e6969c74ULL, 0x3ULL, 0xe0ca90c50069f5cULL},
    {0x980c639ab0530ea3ULL, 0xed877fa5f5f37ff4ULL, 0x0ULL, 0x980c639ab0530ea3ULL},
    {0xec7a7f3eb3b1958fULL, 0x9b00d44c2e9d9c54ULL, 0x1ULL, 0x5179aaf28513f93bULL},
    {0xf04b9b447fcffe9eULL, 0x219b2564021b7efaULL, 0x7ULL, 0x50d9588710f85c8ULL},
    {0xfebaf7fdbc023a65ULL, 0xe46fe801d475a73fULL, 0x1ULL, 0x1a4b0ffbe78c9326ULL},
    {0xf4579814f9b08ad6ULL, 0x2ffb50b52d85f8c4ULL, 0x5ULL, 0x46f048b1612af02ULL},
    {0x4ee8225a5076962bULL, 0x88ebea1cd86c6891ULL, 0x0ULL, 0x4ee8225a5076962bULL},
    {0x20074ce6bdf39781ULL, 0x86144d3ce8401eadULL, 0x0ULL, 0x20074ce6bdf39781ULL},
    {0x6766e02970ebd13bULL, 0x50fb1a2c8308b117ULL, 0x1ULL, 0x166bc5fcede32024ULL},
    {0xaf12b1720f3df2ffULL, 0x12707b546a72d15eULL, 0x9ULL, 0x91e5b7a513496b1ULL},
    {0x2957f644fa81570aULL, 0x21c5dd1fe8b27dc1ULL, 0x1ULL, 0x792192511ced949ULL},
    {0x49ac23d9ed2db968ULL, 0x9a1cd70f77af5bfdULL, 0x0ULL, 0x49ac23d9ed2db968ULL},
};
static const struct vector s64[] = {
    {0x0ULL, 0x1ULL, 0x0ULL, 0x0ULL},
    {0x1ULL, 0x1ULL, 0x1ULL, 0x0ULL},
    {0xffffffffffffffffULL, 0x1ULL, 0xffffffffffffffffULL, 0x0ULL},
    {0xffffffffffffffffULL, 0xffffffffffffffffULL, 0x1ULL, 0x0ULL},
    {0x1ULL, 0xffffffffffffffffULL, 0xffffffffffffffffULL, 0x0ULL},
    {0x8000000000000000ULL, 0x3ULL, 0xd555555555555556ULL, 0xfffffffffffffffeULL},
    {0xffffffffffffffffULL, 0x3ULL, 0x0ULL, 0xffffffffffffffffULL},
    {0xfffffffffffffffeULL, 0x8000000000000000ULL, 0x0ULL, 0xfffffffffffffffeULL},
    {0xafc7f1ee78f16a92ULL, 0xf052c1480af0aed4ULL, 0x5ULL, 0xfe2a2b86423e006eULL},
    {0xfaf352eb6e775ff6ULL, 0x7fe0a2383d3381aULL, 0x0ULL, 0xfaf352eb6e775ff6ULL},
    {0xe3028b14a3e9c932ULL, 0xa5bc8b979576117aULL, 0x0ULL, 0xe3028b14a3e9c932ULL},
    {0xe7d1e8430a413657ULL, 0x1ce61c8a9a5e75feULL, 0x0ULL, 0xe7d1e8430a413657ULL},
    {0x8680da45ea936cefULL, 0xc8df37936cc0120bULL, 0x2ULL, 0xf4c26b1f111348d9ULL},
    {0xe74578a0d6d9efabULL, 0x8dd13924bbf02c16ULL, 0x0ULL, 0xe74578a0d6d9efabULL},
    {0x486eea482070601bULL, 0x2ca15f9cc66d66f5ULL, 0x1ULL, 0x1bcd8aab5a02f926ULL},
    {0x2e9a9ee4200242acULL, 0xefa56c8eaaaa8b8dULL, 0xfffffffffffffffeULL, 0xde57801755759c6ULL},
    {0x31f74689242bc5cdULL, 0x44307e4536c3a308ULL, 0x0ULL, 0x31f74689242bc5cdULL},
    {0x7aba6467cff48ce4ULL, 0x297395bd22a86ea8ULL, 0x2ULL, 0x27d338ed8aa3af94ULL},
    {0xcfcc49b7c5e930f1ULL, 0x4b8eb877b7b06eccULL, 0x0ULL, 0xcfcc49b7c5e930f1ULL},
    {0xee92577a73b4defaULL, 0x4ae4da5f8202a713ULL, 0x0ULL, 0xee92577a73b4defaULL},
    {0xe08d7bee6ef85a58ULL, 0x8e587a3860eeff7cULL, 0x0ULL, 0xe08d7bee6ef85a58ULL},
    {0xc908ef9960daad38ULL, 0x53f02fcda40b91abULL, 0x0ULL, 0xc908ef9960daad38ULL},
    {0x415f9410549132feULL, 0x739abf25945dcbecULL, 0x0ULL, 0x415f9410549132feULL},
    {0xabd8ef76aaf7acafULL, 0xf118e17f4812e782ULL, 0x5ULL, 0xf65c87fa42992725ULL},
    {0xdd193010ba1c5b4cULL, 0x4646e268e0280ec6ULL, 0x0ULL, 0xdd193010ba1c5b4cULL},
    {0x359bb83d67070e33ULL, 0x773ecda6476698a5ULL, 0x0ULL, 0x359bb83d67070e33ULL},
    {0xb64d41e269e21a7fULL, 0xd8a484095816da2bULL, 0x1ULL, 0xdda8bdd911cb4054ULL},
    {0x470f8a3027f11a34ULL, 0x44de3e668932ec80ULL, 0x1ULL, 0x2314bc99ebe2db4ULL},
    {0xa8ae800ec512ad0dULL, 0xaaca292289961ba3ULL, 0x1ULL, 0xfde456ec3b7c916aULL},
    {0x2ee542b55f88bf0bULL, 0x1af6bd788b7396caULL, 0x1ULL, 0x13ee853cd4152841ULL},
    {0xb5f38ade25496bb9ULL, 0xf377568524a02b2ULL, 0xfffffffffffffffcULL, 0xf2d1607f6e717681ULL},
    {0x3579b9faa682de51ULL, 0x9726a8941595b016ULL, 0x0ULL, 0x3579b9faa682de51ULL},
    {0x36bc804d70e97851ULL, 0x460e383da58e3e1cULL, 0x0ULL, 0x36bc804d70e97851ULL},
    {0xfb921171b0240a7dULL, 0xc71730917a95e795ULL, 0x0ULL, 0xfb921171b0240a7dULL},
    {0x5a5d28c9d1c5c004ULL, 0xa978771165dcd085ULL, 0xffffffffffffffffULL, 0x3d59fdb37a29089ULL},
    {0x6c2bf569c9101750ULL, 0x903d89a25431da90ULL, 0x0ULL, 0x6c2bf569c9101750ULL},
    {0xe0338935dc57649ULL, 0x61e4f71fed00754aULL, 0x0ULL, 0xe0338935dc57649ULL},
    {0x1d13f5949487fa84ULL, 0x5c44840c4fa48bceULL, 0x0ULL, 0x1d13f5949487fa84ULL},
    {0x8d3151cbadfff587ULL, 0xb10405536efe41d8ULL, 0x1ULL, 0xdc2d4c783f01b3afULL},
    {0x851339f7e1b3cf60ULL, 0xbae98f1e07468dcULL, 0xfffffffffffffff6ULL, 0xf9e5336aa63fe7f8ULL},
    {0x24a312467cdea368ULL, 0xffaa15941cb8301cULL, 0xffffffffffffff93ULL, 0xe4256b74b1f54ULL},
    {0xa4c0df6d401a336eULL, 0xfae1a5fea2c60c1cULL, 0x11ULL, 0xfbc4d98470f36592ULL},
    {0xf31afbf95247352dULL, 0x9e6bdc0c0ca94bccULL, 0x0ULL, 0xf31afbf95247352dULL},
    {0x87064a1100f3f7dcULL, 0x8dc4f170748908eULL, 0xfffffffffffffff3ULL, 0xfa364e3c5fa34f12ULL},
    {0xe8d402b3328395ULL, 0xfe5e9a1b4f2aa025ULL, 0x0ULL, 0xe8d402b3328395ULL},
    {0x82fb44d8dbecb128ULL, 0x2d13e147c1fbcbb0ULL, 0xfffffffffffffffeULL, 0xdd2307685fe44888ULL},
    {0xc70758553eb1406fULL, 0x1fc566d81a7e9adfULL, 0xffffffffffffffffULL, 0xe6ccbf2d592fdb4eULL},
    {0xe6fa8e2903bf662dULL, 0x11d30c98a43afa19ULL, 0xffffffffffffffffULL, 0xf8cd9ac1a7fa6046ULL},
};
static const struct vector u32[] = {
    {0x0ULL, 0x1ULL, 0x0ULL, 0x0ULL},
    {0x1ULL, 0x1ULL, 0x1ULL, 0x0ULL},
    {0xffffffffULL, 0x1ULL, 0xffffffffULL, 0x0ULL},
    {0xffffffffULL, 0xffffffffULL, 0x1ULL, 0x0ULL},
    {0x1ULL, 0xffffffffULL, 0x0ULL, 0x1ULL},
    {0x80000000ULL, 0x3ULL, 0x2aaaaaaaULL, 0x2ULL},
    {0xffffffffULL, 0x3ULL, 0x55555555ULL, 0x0ULL},
    {0x80000000ULL, 0xffffffffULL, 0x0ULL, 0x80000000ULL},
    {0xfffffffeULL, 0x80000000ULL, 0x1ULL, 0x7ffffffeULL},
    {0x1ae96453ULL, 0xfcf0600fULL, 0x0ULL, 0x1ae96453ULL},
    {0x9114054fULL, 0x545b7da2ULL, 0x1ULL, 0x3cb887adULL},
    {0x5e5fb6d4ULL, 0x566f6bc0ULL, 0x1ULL, 0x7f04b14ULL},
    {0xfbb86a37ULL, 0xf9e703c6ULL, 0x1ULL, 0x1d16671ULL},
    {0xb4b79088ULL, 0x8cff2014ULL, 0x1ULL, 0x27b87074ULL},
    {0x62856e02ULL, 0x4f857205ULL, 0x1ULL, 0x12fffbfdULL},
    {0x2997e751ULL, 0x5453afeeULL, 0x0ULL, 0x2997e751ULL},
    {0xf28cc25aULL, 0x23dfc56bULL, 0x6ULL, 0x1b4e21d8ULL},
    {0x1e097577ULL, 0x53843a5fULL, 0x0ULL, 0x1e097577ULL},
    {0xc7580e0cULL, 0xccbb7090ULL, 0x0ULL, 0xc7580e0cULL},
    {0x2523aaabULL, 0x66508b7bULL, 0x0ULL, 0x2523aaabULL},
    {0xf8650601ULL, 0x4f728523ULL, 0x3ULL, 0xa0d7698ULL},
    {0x8ddd0fbULL, 0xb2f76b97ULL, 0x0ULL, 0x8ddd0fbULL},
    {0xe8fa3b7dULL, 0x18fc6041ULL, 0x9ULL, 0x81ad934ULL},
    {0x376b142dULL, 0x422092f3ULL, 0x0ULL, 0x376b142dULL},
    {0x931aba24ULL, 0xb6a77b84ULL, 0x0ULL, 0x931aba24ULL},
    {0xbf6d688aULL, 0x99acf830ULL, 0x1ULL, 0x25c0705aULL},
    {0x90277e0ULL, 0x58f3b9ffULL, 0x0ULL, 0x90277e0ULL},
    {0xf400b383ULL, 0xb7bfec1eULL, 0x1ULL, 0x3c40c765ULL},
    {0x147cfec3ULL, 0x89297d28ULL, 0x0ULL, 0x147cfec3ULL},
    {0x3ce90feULL, 0x7b263783ULL, 0x0ULL, 0x3ce90feULL},
    {0xbea778caULL, 0xe2810a24ULL, 0x0ULL, 0xbea778caULL},
    {0x252f2e64ULL, 0x321dc071ULL, 0x0ULL, 0x252f2e64ULL},
    {0x11deacb4ULL, 0xa7a0b487ULL, 0x0ULL, 0x11deacb4ULL},
    {0xbe4c60fcULL, 0xad2ec736ULL, 0x1ULL, 0x111d99c6ULL},
    {0x97e96075ULL, 0x51a31438ULL, 0x1ULL, 0x46464c3dULL},
    {0x665c27cdULL, 0xafeab15fULL, 0x0ULL, 0x665c27cdULL},
    {0xeecc201cULL, 0xf9768831ULL, 0x0ULL, 0xeecc201cULL},
    {0x9f4055eULL, 0xfb977871ULL, 0x0ULL, 0x9f4055eULL},
    {0x973c5b1aULL, 0x48edda31ULL, 0x2ULL, 0x560a6b8ULL},
    {0xe4d92525ULL, 0x28ccfa5bULL, 0x5ULL, 0x18d8415eULL},
    {0x53c3dc5cULL, 0xfb0891a8ULL, 0x0ULL, 0x53c3dc5cULL},
    {0xce9e814fULL, 0xf8f61ee8ULL, 0x0ULL, 0xce9e814fULL},
    {0x2f3487fcULL, 0x24261915ULL, 0x1ULL, 0xb0e6ee7ULL},
    {0xf5737665ULL, 0x46b9f1c6ULL, 0x3ULL, 0x2145a113ULL},
    {0x1c99f57cULL, 0x91a9cbf4ULL, 0x0ULL, 0x1c99f57cULL},
    {0x8e9965a1ULL, 0x6870d235ULL, 0x1ULL, 0x2628936cULL},
    {0xc1faca7aULL, 0x14a1f149ULL, 0x9ULL, 0x8494ee9ULL},
    {0xceed9779ULL, 0x7e5c1d83ULL, 0x1ULL, 0x509179f6ULL},
    {0xe7fcc4adULL, 0xe77a285aULL, 0x1ULL, 0x829c53ULL},
};
static const struct vector s32[] = {
    {0x0ULL, 0x1ULL, 0x0ULL, 0x0ULL},
    {0x1ULL, 0x1ULL, 0x1ULL, 0x0ULL},
    {0xffffffffffffffffULL, 0x1ULL, 0xffffffffffffffffULL, 0x0ULL},
    {0xffffffffffffffffULL, 0xffffffffffffffffULL, 0x1ULL, 0x0ULL},
    {0x1ULL, 0xffffffffffffffffULL, 0xffffffffffffffffULL, 0x0ULL},
    {0xffffffff80000000ULL, 0x3ULL, 0xffffffffd5555556ULL, 0xfffffffffffffffeULL},
    {0xffffffffffffffffULL, 0x3ULL, 0x0ULL, 0xffffffffffffffffULL},
    {0xfffffffffffffffeULL, 0xffffffff80000000ULL, 0x0ULL, 0xfffffffffffffffeULL},
    {0xffffffffcc7a6a29ULL, 0xffffffffe0d3e002ULL, 0x1ULL, 0xffffffffeba68a27ULL},
    {0x17f3cac2ULL, 0xffffffff881b5cdcULL, 0x0ULL, 0x17f3cac2ULL},
    {0xffffffffbaccb3b9ULL, 0xfffffffffd4091e5ULL, 0x19ULL, 0xffffffffff7e745cULL},
    {0xffffffffc1e84befULL, 0x5bbcaa42ULL, 0x0ULL, 0xffffffffc1e84befULL},
    {0xffffffffb1c04f89ULL, 0xffffffffe7c7c397ULL, 0x3ULL, 0xfffffffffa6904c4ULL},
    {0xffffffff8ab5c44aULL, 0x5762b55bULL, 0xffffffffffffffffULL, 0xffffffffe21879a5ULL},
    {0x20c48933ULL, 0x67423743ULL, 0x0ULL, 0x20c48933ULL},
    {0x78e2bd9fULL, 0xffffffffc1ed603bULL, 0xffffffffffffffffULL, 0x3ad01ddaULL},
    {0xffffffffd3ee32f9ULL, 0x507eefbdULL, 0x0ULL, 0xffffffffd3ee32f9ULL},
    {0x1951827fULL, 0xffffffffc10f4853ULL, 0x0ULL, 0x1951827fULL},
    {0x15879949ULL, 0xffffffffc48cb0f8ULL, 0x0ULL, 0x15879949ULL},
    {0x6c76025fULL, 0xffffffffdbd50266ULL, 0xfffffffffffffffeULL, 0x2420072bULL},
    {0xffffffffe9b41094ULL, 0xbb11807ULL, 0xffffffffffffffffULL, 0xfffffffff565289bULL},
    {0xffffffff8f7daf71ULL, 0xffffffffffd023ebULL, 0x259ULL, 0xffffffffffd95cbeULL},
    {0xffffffff8a82611eULL, 0xffffffffd24e3d9fULL, 0x2ULL, 0xffffffffe5e5e5e0ULL},
    {0xfffffffff0314cb0ULL, 0x44cb6105ULL, 0x0ULL, 0xfffffffff0314cb0ULL},
    {0xffffffff97c371a5ULL, 0xffffffff8de06065ULL, 0x0ULL, 0xffffffff97c371a5ULL},
    {0x47e5094cULL, 0xffffffffbc20fc27ULL, 0xffffffffffffffffULL, 0x4060573ULL},
    {0x44460540ULL, 0xffffffff82cc70c5ULL, 0x0ULL, 0x44460540ULL},
    {0x35e64d80ULL, 0xffffffff8e85ced9ULL, 0x0ULL, 0x35e64d80ULL},
    {0xffffffffacc5cfd5ULL, 0x10fd836aULL, 0xfffffffffffffffcULL, 0xfffffffff0bbdd7dULL},
    {0xffffffffe6708506ULL, 0x144b1855ULL, 0xffffffffffffffffULL, 0xfffffffffabb9d5bULL},
    {0x6dabd8bcULL, 0x71887c61ULL, 0x0ULL, 0x6dabd8bcULL},
    {0x682b7b5fULL, 0xffffffff8ebad005ULL, 0x0ULL, 0x682b7b5fULL},
    {0x76d9fb47ULL, 0x1fe8365fULL, 0x3ULL, 0x1721582aULL},
    {0xfffffffff6778d22ULL, 0x600804a3ULL, 0x0ULL, 0xfffffffff6778d22ULL},
    {0x42c7203dULL, 0x1aaed5bcULL, 0x2ULL, 0xd6974c5ULL},
    {0x1aa2e28bULL, 0x37c57f32ULL, 0x0ULL, 0x1aa2e28bULL},
    {0x2f8a5011ULL, 0xfffffffff52bcf27ULL, 0xfffffffffffffffcULL, 0x4398cadULL},
    {0x677b0621ULL, 0xffffffffdfe95e5eULL, 0xfffffffffffffffdULL, 0x737213bULL},
    {0x7afadedcULL, 0x18ca0cc2ULL, 0x4ULL, 0x17d2abd4ULL},
    {0x3f6b7d59ULL, 0xffffffffc620b6f9ULL, 0xffffffffffffffffULL, 0x58c3452ULL},
    {0x59a97752ULL, 0xffffffffa41b2af2ULL, 0x0ULL, 0x59a97752ULL},
    {0xffffffffd8dd70f2ULL, 0x160f910dULL, 0xffffffffffffffffULL, 0xffffffffeeed01ffULL},
    {0x2806bdd4ULL, 0x636a4f51ULL, 0x0ULL, 0x2806bdd4ULL},
    {0xffffffffe21a82f5ULL, 0x39759f43ULL, 0x0ULL, 0xffffffffe21a82f5ULL},
    {0x2f76d857ULL, 0xffffffff93a5ef29ULL, 0x0ULL, 0x2f76d857ULL},
    {0xffffffffc514334dULL, 0xfffffffff44bb203ULL, 0x5ULL, 0xffffffffff99b93eULL},
    {0x10812c01ULL, 0x3aa6b300ULL, 0x0ULL, 0x10812c01ULL},
    {0xfed5c98ULL, 0xc0da1c3ULL, 0x1ULL, 0x3dfbad5ULL},
};
static grub_err_t check(grub_command_t cmd, int argc, char **argv)
{
    (void)cmd;
    (void)argc;
    (void)argv;
    unsigned assertions = 0;
    for (unsigned i = 0; i < ARRAY_SIZE(u64); i++) {
        volatile grub_uint64_t a = u64[i].a, b = u64[i].b;
        grub_uint64_t q = a / b, r = a % b;
        if (q != (grub_uint64_t)u64[i].q || r != (grub_uint64_t)u64[i].r)
            return grub_error(GRUB_ERR_TEST_FAILURE, "u64 division vector %u failed", i);
        assertions += 2;
    }
    for (unsigned i = 0; i < ARRAY_SIZE(s64); i++) {
        volatile grub_int64_t a = s64[i].a, b = s64[i].b;
        grub_int64_t q = a / b, r = a % b;
        if (q != (grub_int64_t)s64[i].q || r != (grub_int64_t)s64[i].r)
            return grub_error(GRUB_ERR_TEST_FAILURE, "s64 division vector %u failed", i);
        assertions += 2;
    }
    for (unsigned i = 0; i < ARRAY_SIZE(u32); i++) {
        volatile grub_uint32_t a = u32[i].a, b = u32[i].b;
        grub_uint32_t q = a / b, r = a % b;
        if (q != (grub_uint32_t)u32[i].q || r != (grub_uint32_t)u32[i].r)
            return grub_error(GRUB_ERR_TEST_FAILURE, "u32 division vector %u failed", i);
        assertions += 2;
    }
    for (unsigned i = 0; i < ARRAY_SIZE(s32); i++) {
        volatile grub_int32_t a = s32[i].a, b = s32[i].b;
        grub_int32_t q = a / b, r = a % b;
        if (q != (grub_int32_t)s32[i].q || r != (grub_int32_t)s32[i].r)
            return grub_error(GRUB_ERR_TEST_FAILURE, "s32 division vector %u failed", i);
        assertions += 2;
    }
    grub_jmp_buf env;
    volatile int reached = 0;
    int value = grub_setjmp(env);
    if (!value) {
        reached = 1;
        grub_longjmp(env, 37);
    }
    if (value != 37 || !reached)
        return grub_error(GRUB_ERR_TEST_FAILURE, "Alpha setjmp/longjmp failed");
    value = grub_setjmp(env);
    if (!value)
        grub_longjmp(env, 0);
    if (value != 1)
        return grub_error(GRUB_ERR_TEST_FAILURE, "longjmp zero normalization failed");
    grub_uint64_t start = grub_get_time_ms();
    grub_millisleep(20);
    grub_uint64_t elapsed = grub_get_time_ms() - start;
    if (elapsed < 20 || elapsed > 2000)
        return grub_error(GRUB_ERR_TEST_FAILURE, "Alpha monotonic clock failed");
    grub_printf("PASS: Alpha GRUB runtime (%u arithmetic checks, setjmp, clock)\n", assertions);
    return GRUB_ERR_NONE;
}
void alpha_selftest_init(void)
{
    grub_register_command("alpha_selftest", check, 0, "Validate Alpha compiler runtime and clock.");
}
