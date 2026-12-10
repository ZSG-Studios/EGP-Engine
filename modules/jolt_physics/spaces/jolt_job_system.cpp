/**************************************************************************/
/*  jolt_job_system.cpp                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "jolt_job_system.h"

#include "core/debugger/engine_debugger.h"
#include "core/object/worker_thread_pool.h"
#include "core/os/os.h"
#include "core/os/time.h"
#include "servers/physics_3d/physics_server_3d_manager.h"

#include <Jolt/Physics/PhysicsSettings.h>

void JoltJobSystem::Job::_execute(void *p_user_data) {
	Job *job = static_cast<Job *>(p_user_data);
	// Read before the release, which may destroy the job.
	JoltJobSystem *system = static_cast<JoltJobSystem *>(job->GetJobSystem());

#ifdef DEBUG_ENABLED
	const uint64_t time_start = Time::get_singleton()->get_ticks_usec();
#endif

	job->Execute();

#ifdef DEBUG_ENABLED
	const uint64_t time_end = Time::get_singleton()->get_ticks_usec();
	const uint64_t time_elapsed = time_end - time_start;

	system->timings_lock.lock();
	system->timings_by_job[job->name] += time_elapsed;
	system->timings_lock.unlock();
#endif

	job->Release();

	// The last touch of the job system by this worker: once every task has done this, the job system may be destroyed.
	system->running_tasks.fetch_sub(1, std::memory_order_release);
}

JoltJobSystem::Job::Job(const char *p_name, JPH::ColorArg p_color, JPH::JobSystem *p_job_system, const JPH::JobSystem::JobFunction &p_job_function, JPH::uint32 p_dependency_count) :
		JPH::JobSystem::Job(p_name, p_color, p_job_system, p_job_function, p_dependency_count)
#ifdef DEBUG_ENABLED
		,
		name(p_name)
#endif
{
}

JoltJobSystem::Job::~Job() {
	if (task_id != -1) {
		WorkerThreadPool::get_singleton()->wait_for_task_completion(task_id);
	}
}

void JoltJobSystem::Job::queue() {
	AddRef();

	// Ideally we would use Jolt's actual job name here, but I'd rather not incur the overhead of a memory allocation or
	// thread-safe lookup every time we create/queue a task. So instead we use the same cached description for all of them.
	static const String task_name(PhysicsServer3DManager::JOLT_PHYSICS_NAME);

	static_cast<JoltJobSystem *>(GetJobSystem())->running_tasks.fetch_add(1, std::memory_order_relaxed);
	task_id = WorkerThreadPool::get_singleton()->add_native_task(&_execute, this, true, task_name);
}

int JoltJobSystem::GetMaxConcurrency() const {
	return thread_count;
}

JoltJobSystem::Job *JoltJobSystem::_create_job(const char *p_name, JPH::ColorArg p_color, const JPH::JobSystem::JobFunction &p_job_function, JPH::uint32 p_dependency_count) {
	Job *job = nullptr;

	while (true) {
		JPH::uint32 job_index = jobs->ConstructObject(p_name, p_color, this, p_job_function, p_dependency_count);

		if (job_index != JPH::FixedSizeFreeList<Job>::cInvalidObjectIndex) {
			job = &jobs->Get(job_index);
			live_jobs.fetch_add(1, std::memory_order_relaxed);
			break;
		}

		WARN_PRINT_ONCE("Jolt Physics job system exceeded the maximum number of jobs. This should not happen. Please report this. Waiting for jobs to become available...");

		OS::get_singleton()->delay_usec(100);

		_reclaim_jobs();
	}

	return job;
}

JPH::JobHandle JoltJobSystem::CreateJob(const char *p_name, JPH::ColorArg p_color, const JPH::JobSystem::JobFunction &p_job_function, JPH::uint32 p_dependency_count) {
	Job *job = _create_job(p_name, p_color, p_job_function, p_dependency_count);

	// This will increment the job's reference count, so must happen before we queue the job
	JPH::JobHandle job_handle(job);

	if (p_dependency_count == 0) {
		QueueJob(job);
	}

	return job_handle;
}

void JoltJobSystem::CreateJobs(const char *p_name, JPH::ColorArg p_color, const JPH::JobSystem::JobFunction &p_job_function, JPH::JobHandle *r_jobs, JPH::uint32 p_job_count, JPH::uint32 p_dependency_count) {
	for (JPH::uint32 i = 0; i < p_job_count; ++i) {
		Job *job = _create_job(p_name, p_color, p_job_function, p_dependency_count);

		// This will increment the job's reference count, so must happen before we queue the job
		r_jobs[i] = JPH::JobHandle(job);

		if (p_dependency_count == 0) {
			QueueJob(job);
		}
	}
}

void JoltJobSystem::QueueJob(JPH::JobSystem::Job *p_job) {
	static_cast<Job *>(p_job)->queue();
}

void JoltJobSystem::QueueJobs(JPH::JobSystem::Job **p_jobs, JPH::uint p_job_count) {
	for (JPH::uint i = 0; i < p_job_count; ++i) {
		QueueJob(p_jobs[i]);
	}
}

void JoltJobSystem::FreeJob(JPH::JobSystem::Job *p_job) {
	// Called by whichever thread drops the job's last reference, often a worker after the step.
	// Jolt frees a job through the job system that made it, and only that system's free list may destroy it.
	ERR_FAIL_COND_MSG(p_job->GetJobSystem() != this, "A Jolt Physics job was freed through a job system that did not make it.");
	_push_completed(static_cast<Job *>(p_job));
}

void JoltJobSystem::_push_completed(Job *p_job) {
	Job *prev_head = completed_head.load(std::memory_order_relaxed);

	do {
		p_job->completed_next.store(prev_head, std::memory_order_relaxed);
	} while (!completed_head.compare_exchange_weak(prev_head, p_job, std::memory_order_release, std::memory_order_relaxed));
}

JoltJobSystem::Job *JoltJobSystem::_pop_completed() {
	// Takes the whole list at once, so a job destroyed and made again at the same address cannot be mistaken for the old
	// head (no ABA), whatever the workers push meanwhile.
	return completed_head.exchange(nullptr, std::memory_order_acquire);
}

void JoltJobSystem::_reclaim_jobs() {
	Job *job = _pop_completed();

	while (job != nullptr) {
		Job *next = job->completed_next.load(std::memory_order_relaxed);
		jobs->DestructObject(job);
		live_jobs.fetch_sub(1, std::memory_order_release);
		job = next;
	}
}

JoltJobSystem::JoltJobSystem() :
		JPH::JobSystemWithBarrier(JPH::cMaxPhysicsBarriers),
		thread_count(MAX(1, WorkerThreadPool::get_singleton()->get_thread_count())) {
	jobs = new JPH::FixedSizeFreeList<Job>();
	jobs->Init(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsJobs);
}

JoltJobSystem::~JoltJobSystem() {
	// A worker can still be in _execute after the step's barrier was passed (timing the job, then dropping its last
	// reference, which pushes it here). Every queued task finishes, so wait for all of them: after that no worker holds a
	// job or touches this job system.
	while (running_tasks.load(std::memory_order_acquire) > 0) {
		OS::get_singleton()->delay_usec(100);
	}

	_reclaim_jobs();

	// A job still alive now is held by a JobHandle or barrier that was never released: a bug, reported here. The jobs'
	// memory is left allocated, so the holder can still read and write its job, but releasing it afterwards calls FreeJob on
	// this destroyed job system, which is undefined.
	const uint32_t leaked = live_jobs.load(std::memory_order_acquire);
	ERR_FAIL_COND_MSG(leaked > 0, vformat("Jolt Physics job system destroyed with %d jobs never released: a JobHandle or barrier was leaked. Their memory is left allocated.", leaked));

	delete jobs;
	jobs = nullptr;
}

void JoltJobSystem::pre_step() {
	// Nothing to do.
}

void JoltJobSystem::post_step() {
	_reclaim_jobs();
}

#ifdef DEBUG_ENABLED

void JoltJobSystem::flush_timings(const char *p_label) {
	const StringName profiler_name = SNAME("servers");

	EngineDebugger *engine_debugger = EngineDebugger::get_singleton();

	// A worker whose job finished after the step's barrier can still be adding its time, so take the times out and reset
	// them under the lock, and build the profiler's data after releasing it.
	timings_to_flush.clear();
	timings_lock.lock();

	for (KeyValue<const void *, uint64_t> &E : timings_by_job) {
		timings_to_flush.push_back(E);
		E.value = 0;
	}

	timings_lock.unlock();

	if (engine_debugger->is_profiling(profiler_name)) {
		Array timings;

		for (const KeyValue<const void *, uint64_t> &E : timings_to_flush) {
			timings.push_back(static_cast<const char *>(E.key));
			timings.push_back(USEC_TO_SEC(E.value));
		}

		timings.push_front(p_label);

		engine_debugger->profiler_add_frame_data(profiler_name, timings);
	}
}

#endif
