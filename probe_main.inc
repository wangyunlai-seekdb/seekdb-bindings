// Copyright (c) 2026 OceanBase. SPDX-License-Identifier: Apache-2.0
using oceanbase::common::check_startup_stack;
using oceanbase::common::get_native_stackattr;
using oceanbase::common::OB_SUCCESS;
using oceanbase::common::OB_NOT_SUPPORTED;

void verify(bool passed, const char *case_name) {
  if (!passed) {
    std::fprintf(stderr, "FAIL %s\n", case_name);
    std::exit(1);
  }
}

size_t current_stack_size() {
  void *low = nullptr;
  size_t size = 0;
  verify(get_native_stackattr(low, size) == OB_SUCCESS && low != nullptr && size > 0,
         "read physical stack size");
  return size;
}

struct WorkerResult {
  size_t stack_size = 0;
  int status = 0;
};

void *probe_entry(void *argument) {
  auto &result = *static_cast<WorkerResult *>(argument);
  result.stack_size = current_stack_size();
  result.status = check_startup_stack("controlled startup thread");
  return nullptr;
}

int main() {
  const size_t entry_size = current_stack_size();
  int status = check_startup_stack("startup probe");
  std::printf("DEFAULT entry_bytes=%zu status=%d\n", entry_size, status);
  verify(entry_size >= 256 * 1024 && status == OB_SUCCESS,
         "default entry and default worker accepted");

  pthread_attr_t attr;
  verify(pthread_attr_init(&attr) == 0, "init short entry attributes");
  verify(pthread_attr_setstacksize(&attr, 128 * 1024) == 0, "request short entry stack");
  pthread_t short_entry;
  WorkerResult result;
  verify(pthread_create(&short_entry, &attr, probe_entry, &result) == 0, "create short entry");
  verify(pthread_attr_destroy(&attr) == 0 && pthread_join(short_entry, nullptr) == 0,
         "join short entry");
  std::printf("SMALL_ENTRY bytes=%zu status=%d\n", result.stack_size, result.status);
  verify(result.stack_size < 256 * 1024 && result.status == OB_NOT_SUPPORTED,
         "reject short entry stack");

  worker_stack_override = 128 * 1024;
  status = check_startup_stack("normal entry with controlled worker");
  std::printf("SMALL_WORKER status=%d\n", status);
  verify(status == OB_NOT_SUPPORTED, "reject short default worker");

  worker_stack_override = 256 * 1024;
  status = check_startup_stack("normal entry with minimum worker");
  std::printf("MIN_WORKER status=%d\n", status);
  verify(status == OB_SUCCESS, "accept minimum worker stack");
  std::puts("PASS startup stack checks");
  return 0;
}
