# The base is a build image from .docker, which holds a compiled source tree.
ARG BASE_IMAGE=nimf-regression-ubuntu.2404:base
FROM ${BASE_IMAGE}
USER root
COPY tests/regression/install-deps.sh /tmp/install-deps.sh
RUN bash /tmp/install-deps.sh
COPY . /nimf
RUN bash /nimf/tests/regression/build-package.sh /nimf
RUN bash /nimf/tests/regression/probes/build.sh /nimf /usr/local/bin
# The unit suite runs "make check" in the tree of the base image, which cannot
# move because it holds absolute paths.
RUN if [ -d /home/builduser/src ]; then \
      chmod 755 /home/builduser && ln -s /home/builduser/src /src; \
    fi \
 && make -C /src/ check TESTS= \
 && chown -R tester /src/
USER tester
WORKDIR /
ENTRYPOINT []
CMD ["bash", "/nimf/tests/regression/run-suites.sh"]
