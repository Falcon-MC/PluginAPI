using System;
using System.Collections.Generic;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Falcon.Interop
{
    internal sealed unsafe class PluginCallback
    {
        private PluginCallback(nint plugin, object target)
        {
            Plugin = plugin;
            Target = target;
        }

        internal nint Plugin { get; }

        internal object Target { get; }

        internal static void* Keep(nint plugin, object target)
        {
            GCHandle handle = GCHandle.Alloc(new PluginCallback(plugin, target));
            return (void*)GCHandle.ToIntPtr(handle);
        }

        internal static void Release(void* userData)
        {
            GCHandle.FromIntPtr((nint)userData).Free();
        }

        // freed a tick later: an event being dispatched still calls the handlers of its snapshot
        internal static void ReleaseLater(nint plugin, nint userData)
        {
            if (userData == 0)
            {
                return;
            }

            if (NativeApi.Table->scheduleTask((FalconPlugin*)plugin, &ReleaseTask, (void*)userData, 1, 0) == 0)
            {
                Release((void*)userData);
            }
        }

        // callbacks a plugin can drop again, by subscription or task id; ids are unique across plugins
        internal static readonly Dictionary<ulong, nint> Subscriptions = new Dictionary<ulong, nint>();

        internal static readonly Dictionary<ulong, nint> Tasks = new Dictionary<ulong, nint>();

        internal static readonly Dictionary<nint, ulong> TaskIds = new Dictionary<nint, ulong>();

        internal static void Retire(nint plugin, Dictionary<ulong, nint> callbacks, ulong id)
        {
            nint userData;
            if (!callbacks.Remove(id, out userData))
            {
                return;
            }

            TaskIds.Remove(userData);
            ReleaseLater(plugin, userData);
        }

        [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
        private static void ReleaseTask(void* userData)
        {
            Release(userData);
        }

        internal static TResult Run<TState, TResult>(void* userData, bool release, string where, TState state,
                                                     Func<object, TState, TResult> body, TResult fallback)
        {
            nint previous = PluginScope.Current;
            nint plugin = previous;
            try
            {
                GCHandle handle = GCHandle.FromIntPtr((nint)userData);
                PluginCallback callback = (PluginCallback)handle.Target!;
                if (release)
                {
                    handle.Free();
                }

                plugin = callback.Plugin;
                PluginScope.Set(plugin);
                return body(callback.Target, state);
            }
            catch (Exception exception)
            {
                NativeApi.Report(plugin, where, exception);
                return fallback;
            }
            finally
            {
                PluginScope.Set(previous);
            }
        }
    }
}
