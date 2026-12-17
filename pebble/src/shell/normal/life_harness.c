/* SPDX-License-Identifier: Apache-2.0 */

#ifdef CONFIG_LIFE_HARNESS

#include "life_harness_package.h"

#include <string.h>

#include <pbl/crypto/sha256.h>
#include <pbl/fs/fs.h>

#include <pebble/process_management/app_install_manager.h>
#include <pebble/services/process_management/app_storage.h>
#include <pebble/shell/normal/life_harness.h>

static bool prv_matches_file(AppInstallId id) {
  char name[APP_FILENAME_MAX_LENGTH];
  app_storage_get_file_name(name, sizeof(name), id, PebbleTask_App);
  struct pbl_fs_file file;
  if (pbl_fs_open(&file, name, PBL_FS_O_READ) < 0) {
    return false;
  }
  bool match = false;
  if (pbl_fs_size(&file) == LH_APP_BYTES) {
    struct pbl_sha256_ctx sha;
    pbl_sha256_init(&sha);
    uint8_t buf[256];
    size_t remaining = LH_APP_BYTES;
    while (remaining) {
      const size_t n = remaining < sizeof(buf) ? remaining : sizeof(buf);
      if (pbl_fs_read(&file, buf, n) != (int)n) {
        break;
      }
      pbl_sha256_update(&sha, buf, n);
      remaining -= n;
    }
    uint8_t digest[PBL_SHA256_DIGEST_SIZE];
    pbl_sha256_final(&sha, digest);
    match = !remaining && memcmp(digest, s_lh_digest, sizeof(digest)) == 0;
  }
  pbl_fs_close(&file);
  return match;
}

AppInstallId life_harness_verified_voice_app(void) {
  static const Uuid uuid = LH_APP_UUID;
  const AppInstallId id = app_install_get_id_for_uuid(&uuid);
  if (!app_install_id_from_app_db(id) || !prv_matches_file(id)) {
    return INSTALL_ID_INVALID;
  }
  return app_install_get_id_for_uuid(&uuid) == id ? id : INSTALL_ID_INVALID;
}

#endif
